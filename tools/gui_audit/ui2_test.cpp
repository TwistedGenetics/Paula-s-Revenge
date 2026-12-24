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
#include <chrono>
#include <functional>
#include <typeinfo>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Diagnostics.h"
#include "engine/BuiltinSynths.h"
#include "engine/Tg101Synth.h"   // (CP21 item 57)
#include "engine/HelixSynth.h"
#include "engine/SongOps.h"
#include "ui/SynthPresets.h"
#include "ui/InlineEdit.h"
#include "ui/ModPage.h"
#include "ui/BankEdit.h"   // (MOD-V4 B)
#include "ui/ModOverview.h"
#include "ui/TablePage.h"
#include "engine/FxLibrary.h"
#include "engine/FactoryTables.h"
#include "ui/PresetBrowser.h"
#include "ui/DeviceModPanel.h"
#include "ui/GateStepEditor.h"
#include "engine/DeviceMods.h"
#include "engine/Modulation.h"
#include "SongFile.h"
#include "ui/modern/ModernTheme.h"
#include "ui/LfoShapeSelector.h"   // (Mac feedback MF-001)
#include "ui/SpectrumAnalyser.h"   // (Mac feedback MF-005)
#include "run_guard.h"
#include "test_plugins.h"
#include "native_check.h"
#include "BouncePoc.h"   // (CP16 review s8: the PW08 demonstration song)
#include <cstdio>
#include <cmath>
#include <thread>
#include <atomic>
#include <set>
#include <map>

static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
// (NEW-042) until every message posted before this point has been handled - e.g. a click from Button::triggerClick, which
// JUCE delivers as a message. A marker posted now runs after them (the message queue keeps their order), so this waits for
// exactly that and no longer: no fixed delay (pump (1) may return having run nothing - JUCE's macOS loop stops when its
// millisecond clock ticks over). The limit only turns a message that never arrives into a failure instead of a hang
static bool settle (int limitMs = 10000)
{
    auto done = std::make_shared<std::atomic<bool>> (false);
    juce::MessageManager::callAsync ([done] { done->store (true); });
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) limitMs;
    while (! done->load() && juce::Time::getMillisecondCounter() < end) pump (5);
    return done->load();
}
// (CP20 review s3) until a condition holds - a background render ending, a timer's effect - by a monotonic clock, never by a count of
// pumps: pump (1) can return having run nothing on macOS (NEW-042), so a count bounds nothing. The limit only turns a condition that never
// comes into a failure instead of a hang
static bool waitUntil (const std::function<bool()>& cond, double limitMs = 60000.0)
{
    const auto t0 = std::chrono::steady_clock::now();
    while (! cond() && std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() < limitMs) pump (5);
    return cond();
}
static juce::String report;
static int failures = 0, checks = 0;
static void line (const juce::String& s) { report << s << "\n"; std::printf ("%s\n", s.toRawUTF8()); }
static void check (bool ok, const juce::String& what) { ++checks; if (! ok) ++failures; line ((ok ? "  PASS  " : "  FAIL  ") + what); prv_test::runGuardProgress (what.toRawUTF8(), checks); }

// (NEW-031) the test song, made on the heap: a Song is ~265 KB with the TABLE BANK, and a test function holding a few of
// them (or a whole PaulaProcessor) outgrew Windows' 1 MB main-thread stack - audioDropdown's frame was 1.4 MB (GCC
// -fstack-usage). The test program's large objects live on the heap, as the app's have since Test Build 4 (NEW-036)
static std::unique_ptr<prv::Song> song()
{
    auto held = std::make_unique<prv::Song>(); auto& s = *held;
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
    return held;
}

struct Rig
{
    std::unique_ptr<PaulaProcessor> proc;
    std::unique_ptr<PaulaEditor> ed;
    explicit Rig (int skin, int w = 1440, int h = 940)
    {
        proc = std::make_unique<PaulaProcessor>();
        proc->prepareToPlay (48000, 480);
        proc->replaceSong (std::move (*song()));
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
        int bad = 0, inMenu = 0, inList = 0;
        for (auto* b : chrome)
        {
            const bool over = std::find (ed.fileOverflow.begin(), ed.fileOverflow.end(), b) != ed.fileOverflow.end()
                           || std::find (ed.viewOverflow.begin(), ed.viewOverflow.end(), b) != ed.viewOverflow.end();
            if (over) ++inMenu;
            // (POLAR Design A revision 2) the six model keys are AUDIO's list; SAVE MOD, RENDER WAV, EXPORT SAMPLES, A- and A+ are
            // in the grouped menu: the key itself is not shown, its command is still reached - checked against the real menu below
            // (PG-020) under MUTATOR and POLAR the six models and the four options are AUDIO's list: each of its entries presses one
            bool inAudio = false;
            for (int id : { 1, 2, 3, 4, 5, 6, 101, 102, 103, 104 }) inAudio = inAudio || ed.audioMenuKey (id) == b;
            const bool moved = (ed.audioBtn.isVisible() && inAudio)
                            || (ed.isPolarR2() && (b == &ed.zoomOut || b == &ed.zoomIn || b == &ed.saveModBtn || b == &ed.renderWavBtn || b == &ed.exportSamplesBtn));
            if (moved) ++inList;
            if (! prv::ui::modern::appliesTo (*b) || ! (b->onClick || b->getClickingTogglesState()) || ! (b->isVisible() || over || moved)) { ++bad; line ("        " + b->getButtonText()); }
        }
        if (ed.isPolarR2())
        {
            juce::StringArray names;
            const auto menu = ed.buildAppMenu();
            for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
            {
                names.add (it.getItem().text);
                if (it.getItem().subMenu != nullptr) for (juce::PopupMenu::MenuItemIterator j (*it.getItem().subMenu); j.next();) names.add (j.getItem().text);
            }
            for (auto* n : { "Save MOD...", "Render WAV...", "Export Samples...", "Larger (A+)" }) if (! names.contains (n)) { ++bad; line (juce::String ("        not in the menu: ") + n); }
            if (! ed.audioBtn.isVisible() || ! ed.audioBtn.onClick) { ++bad; line ("        AUDIO"); }
        }
        check (bad == 0, "all " + juce::String ((int) chrome.size()) + " window keys are modern, wired and reachable (" + juce::String (inMenu) + " in MORE at this width"
                         + (inList > 0 ? ", " + juce::String (inList) + " through AUDIO's list or the grouped menu" : juce::String()) + ")");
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
        check (std::abs (pl.options.stereoSep - 0.5f) < 1e-4f && std::abs (r.proc->monitor() - 0.25f) < 1e-4f && std::abs (pl.options.studyGain - 1.0f) < 1e-9f,
               "SEP and VOL sliders set the separation and MONITOR (PW.4 C04: the processor's listening level, not the player's)");
        if (ed.isPolarR2()) check (! ed.sepSlider.isVisible() && ! ed.volSlider.isVisible() && ! ed.volBox.isVisible() && ed.masterDial.isVisible() && ed.masterPercent() == 25,
                                   "POLAR revision 2: VOL is the MONITOR dial (showing the 25% just set); the SEP and VOL sliders are not shown (SEP is in the menu)");
        else check (ed.sepSlider.isVisible() && ed.volSlider.isVisible() && ! ed.volBox.isVisible(), "SEP and VOL shown (the VOL box is the retro layout's)");
        ed.setMasterPercent (100, false);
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
        // (PG-018 / PG-019) no pan in the header: its row shows the track's name, a click there selects the track and leaves the
        // pan alone; a double-click names the track; panning stays the mixer's
        {
            const int t0 = pe.firstTrack() + 1;
            const auto panWas = r.proc->song.trackPan[(size_t) t0];
            const auto nr = pe.nameRowRect (1);
            st.track = pe.firstTrack();
            pe.mouseDown (mouseAt (pe, { nr.getRight() - 2, nr.getCentreY() })); pe.mouseUp (mouseAt (pe, { nr.getRight() - 2, nr.getCentreY() }));
            check (pe.nameRow() && r.proc->song.trackPan[(size_t) t0] == panWas && st.track == t0 && pe.panDragTrack < 0,
                   "the header's lower row (PAN's, before) shows the name: a click there selects track " + juce::String (t0 + 1) + " and pans nothing");
            const auto hdr = pe.headerRect (1);
            check (nr.getY() > pe.muteRect (1).getBottom() - 1 && nr.getBottom() <= hdr.getBottom() && pe.headerH() == pe.tabH() + pe.scopeH(),
                   "... below M and S, inside the same header (no taller: " + juce::String (pe.tabH(), 1) + " px)");
            pe.mouseDoubleClick (mouseAt (pe, nr.getCentre())); pump (2);
            const bool box = pe.trackNameEdit != nullptr && pe.trackNameEdit->isVisible() && pe.trackNameEdit->getBounds().getCentreY() >= juce::roundToInt (nr.getY());
            if (pe.trackNameEdit != nullptr) { pe.trackNameEdit->setText ("LONG BASS RESAMP", false); pe.trackNameEdit->onReturnKey(); }
            pump (2);
            check (box && juce::String (r.proc->song.trackNames[(size_t) t0]) == "LONG BASS RESAMP", "a double-click on it names the track, the box where the name is shown");
            r.proc->withLock ([&] { r.proc->song.trackNames[(size_t) t0].clear(); });
            st.fourTrackView = true; pe.resized(); pump (2);
            check (! pe.nameRow(), "BIG VIEW keeps its header as it was (the name in the top row)");
            st.fourTrackView = false; pe.resized(); pump (2);
        }
        // a cell: a click puts the cursor there
        const float y = pe.headerH() + pe.rowH() * 5.5f;
        pe.mouseDown (mouseAt (pe, { pe.colX (0, 0) + 2, y })); pe.mouseUp (mouseAt (pe, { pe.colX (0, 0) + 2, y }));
        check (st.line == (int) pe.getViewTop() + 5 && st.track == pe.firstTrack(), "a click on a cell moves the cursor to it");
        // genuine analysis data in the spectrum and the meters
        st.track = 0; if (! pl.isPlaying()) { ed.playSongBtn.triggerClick(); pump (20); }
        if (! pl.isPlaying()) { line ("        (> SONG did not start it here: seqPos " + juce::String (st.seqPos) + ", seq " + juce::String ((int) r.proc->song.sequence.size()) + ", block " + juce::String (st.block) + ")"); r.proc->withLock ([&] { pl.playSong (0); }); }
        for (int k = 0; k < 40; ++k) { r.play (4); ed.refreshMeters(); }
        line ("        (playing " + juce::String ((int) pl.isPlaying()) + ", out " + juce::String (pl.uiOutL.load(), 4) + ")");
        float sum = 0; for (float v : ed.spectrum.levels01()) sum += v;
        check (sum > 1.0f, "the spectrum shows the playing song (bands sum " + juce::String (sum, 2) + ")");
        check (ed.outMeter.l > 0.01f && ed.outMeter.r > 0.01f, "L / R meters show its level");
        {
            // (PW.6, AUDIO-01) the top bar's L / R and the mixer's MASTER strip: the same measurement, scale and fall - and MONITOR moves neither
            using V = PaulaProcessor::EditorState::View;
            const auto view0 = r.proc->editorState.view;
            ed.setView (V::Mixer); ed.mixer.showStrips(); pump (3);
            const auto* mf = ed.mixer.masterMeter();
            float apart = 0, seen = 0, seenQuiet = 0;
            const float mon = r.proc->monitor();
            for (int pass = 0; pass < 2; ++pass)
            {
                r.proc->setMonitor (pass == 0 ? mon : 0.1f);
                for (int k = 0; k < 90; ++k)
                {
                    r.play (2); ed.outMeter.tick(); ed.mixer.tickMeters();
                    if (k < 20 || mf == nullptr) continue;   // (from when both have been looking)
                    apart = std::max (apart, std::abs (ed.outMeter.l - mf->levelNow())); (pass == 0 ? seen : seenQuiet) = std::max (pass == 0 ? seen : seenQuiet, mf->levelNow());
                }
            }
            r.proc->setMonitor (mon); ed.setView (view0); pump (3);
            check (mf != nullptr && seen > 0.01f && seenQuiet > 0.5f * seen && apart < 0.02f * seen,
                   "AUDIO-01: the top bar and the MASTER strip read the same (peak " + juce::String (seen, 3) + ", at most " + juce::String (apart, 4) + " apart; MONITOR at 10 %: peak " + juce::String (seenQuiet, 3) + ")");
        }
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
        uint64_t h = 0;   // (checkpoint 11: unsigned, so it wraps by definition - signed, it overflowed: undefined behaviour, UBSan)
        for (auto& b : r.proc->song.blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < 8; ++t) { auto c = b.at (l, t); h = h * 31u + (uint64_t) (c.note * 7 + c.instr * 3 + c.cmd + c.param); }
        s << " cells " << juce::String::toHexString ((juce::int64) h);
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
            controls = without = 0; first.clear();
            walk (*r.ed, [&] (juce::Component& c)
            {
                auto* par = c.getParentComponent();
                if (par == nullptr || ! juce::String (typeid (*par).name()).contains ("MixStrip") || ! c.isVisible()) return;
                ++controls;
                if (tipOf (&c).isEmpty()) { ++without; if (first.isEmpty()) first = (dynamic_cast<juce::Button*> (&c) != nullptr ? dynamic_cast<juce::Button*> (&c)->getButtonText() : juce::String (typeid (c).name())) + " in " + juce::String (typeid (*par).name()); }
            });
            check (controls >= 40 && without == 0, "mixer strips: " + juce::String (controls) + " controls, " + juce::String (without) + " without a tooltip" + (first.isNotEmpty() ? " (" + first + ")" : juce::String()) + sk);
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
            // (Beta 3.1: the header has three rows - the marker row, the position number, the block's name)
            const float mh = lane.markerRowH();
            auto head = [&] (int pos) { auto c = lane.columnRect (pos); return juce::Point<float> (c.getCentreX(), mh + (hh - mh) * 0.3f); };
            auto mark = [&] (int pos) { auto c = lane.columnRect (pos); return juce::Point<float> (c.getCentreX(), mh * 0.5f); };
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
            click (mark (2));
            check (lane.seqOps().selStart() == 2 && lane.seqOps().selEnd() == 4, "a click on VERSE's name: the whole section, 2-4 (" + juce::String (lane.seqOps().selStart()) + "-" + juce::String (lane.seqOps().selEnd()) + ")" + sk);
            const int blocksBefore = (int) song.blocks.size();
            lane.keyPressed (K ('c', cmd, 0));
            lane.seqOps().select (7, 7);
            lane.keyPressed (K ('v', cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2 2 3 4" && secText() == "0:INTRO 2:VERSE 5:CHORUS 8:VERSE" && (int) song.blocks.size() == blocksBefore,
                   "copy VERSE, paste after the end: the same blocks again, with its name (" + seqText() + " | " + secText() + ")" + sk);
            // PF-014 (as corrected at checkpoint 2): copy a block, select another, PASTE TO BLOCK - the copied block's contents
            // into the destination, which keeps its number, its name and its places in the song; no block, no position made
            {
                r.proc->history.undo(); ed.refreshAll(); pump (2);   // (the paste above, out of the way)
                auto cellsSame = [&] (int a, int b, int lines) { for (int l = 0; l < lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& x = song.blocks[(size_t) a].at (l, t); const auto& y = song.blocks[(size_t) b].at (l, t);
                                                                 if (x.note != y.note || x.instr != y.instr || x.cmd != y.cmd || x.param != y.param || x.cmd2 != y.cmd2 || x.param2 != y.param2) return false; } return true; };
                r.proc->withLock ([&] { auto& c = song.blocks[1].at (5, 3); c.note = 40; c.instr = 7; c.cmd = 12; c.param = 0x20; c.cmd2 = 10; c.param2 = 0x0f; });
                const auto seqBefore = seqText(); const auto secBefore = secText(); const int nBlocks = (int) song.blocks.size();
                lane.seqOps().select (1, 1); lane.keyPressed (K ('c', cmd, 0));                 // copy position 1: block 1
                lane.seqOps().select (3, 3); lane.keyPressed (K ('v', cmd | shift, 0)); pump (2);   // into position 3's block: 3 (the same length)
                check (cellsSame (3, 1, 64) && song.blocks[3].at (5, 3).instr == 7 && song.blocks[3].at (5, 3).param == 0x20 && song.blocks[3].at (5, 3).param2 == 0x0f,
                       "PASTE TO BLOCK (Cmd+Shift+V): block 3 now holds block 1's notes, instruments and both effect columns" + sk);
                check (song.blocks[3].name == "B3" && seqText() == seqBefore && secText() == secBefore && (int) song.blocks.size() == nBlocks && song.blocks[1].name == "B1",
                       "... block 3 keeps its name; no block made, no position added (" + seqText() + "; " + juce::String ((int) song.blocks.size()) + " blocks)" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                const bool undone = song.blocks[3].at (0, 0).note == 33 && song.blocks[3].at (5, 3).note == 0;
                r.proc->history.redo(); ed.refreshAll(); pump (2);
                check (undone && cellsSame (3, 1, 64) && song.blocks[3].name == "B3", "undo: block 3 as it was; redo: the paste again" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                // different lengths: it asks; nothing is cut without being said
                auto saved = prv::ui::menuHook();
                juce::StringArray asked; juce::String title; std::function<void (int)> answer;
                prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)> f) { title = t; asked = names; answer = f; };
                lane.seqOps().select (0, 0); lane.keyPressed (K ('c', cmd, 0));                     // block 0: 64 lines
                r.proc->withLock ([&] { song.blocks[0].at (40, 1).note = 50; song.blocks[0].at (63, 0).cmd = 12; });
                lane.keyPressed (K ('c', cmd, 0));
                lane.seqOps().select (4, 4); lane.keyPressed (K ('v', cmd | shift, 0)); pump (2);   // into block 4: 24 lines
                const bool nothingYet = song.blocks[4].lines == 24 && song.blocks[4].at (0, 0).note == 34;
                check (asked.size() == 3 && title.contains ("24 LINES") && title.contains ("COPY 64") && asked[0].contains ("64 LINES") && asked[1].contains ("LINES 24-63 ARE LEFT OUT") && asked[1].contains (juce::String (prv::blockLinesUsedFrom (song.blocks[0], 24)) + " OF THEM HOLD") && prv::blockLinesUsedFrom (song.blocks[0], 24) >= 2 && nothingYet,
                       "a 64-line copy into a 24-line block: it asks first, saying what keeping 24 lines leaves out (" + (asked.size() > 1 ? asked[1] : juce::String ("no question")) + ")" + sk);
                if (answer) answer (2); pump (2);
                check (song.blocks[4].lines == 24 && song.blocks[4].at (0, 0).note == 34, "CANCEL: nothing pasted" + sk);
                lane.keyPressed (K ('v', cmd | shift, 0)); pump (2); if (answer) answer (0); pump (2);
                check (song.blocks[4].lines == 64 && cellsSame (4, 0, 64) && song.blocks[4].name == "B4" && seqText() == seqBefore, "take the copy's length: block 4 is 64 lines, all of the copy, still B4, the song's positions unchanged" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (song.blocks[4].lines == 24 && song.blocks[4].at (0, 0).note == 34, "undo: block 4 is 24 lines again, its own notes back" + sk);
                lane.keyPressed (K ('v', cmd | shift, 0)); pump (2); if (answer) answer (1); pump (2);
                check (song.blocks[4].lines == 24 && cellsSame (4, 0, 24) && song.blocks[4].name == "B4", "keep 24 lines: the copy's first 24 lines" + sk);
                r.proc->history.undo();
                // a shorter copy into a longer block, keeping the length: the rest is left empty
                lane.seqOps().select (4, 4); lane.keyPressed (K ('c', cmd, 0));
                lane.seqOps().select (2, 2); lane.keyPressed (K ('v', cmd | shift, 0)); pump (2);
                const bool q2 = asked.size() == 3 && asked[1].contains ("THE REST IS LEFT EMPTY");
                if (answer) answer (1); pump (2);
                bool restEmpty = true; for (int l = 24; l < 64; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) restEmpty = restEmpty && song.blocks[2].at (l, t).note == 0 && song.blocks[2].at (l, t).cmd == 0;
                check (q2 && song.blocks[2].lines == 64 && cellsSame (2, 4, 24) && restEmpty, "a 24-line copy into a 64-line block, keeping 64: the copy, then empty lines" + sk);
                r.proc->history.undo();
                // the same from the pattern (Cmd+Shift+C, Cmd+Shift+V) and the Block Menu; nothing copied: says so, changes nothing
                st.block = 1; ed.refreshAll(); ed.pattern.keyPressed (K ('c', cmd | shift, 0));
                st.block = 5; ed.refreshAll(); ed.pattern.keyPressed (K ('v', cmd | shift, 0)); pump (2);
                check (cellsSame (5, 1, 64) && song.blocks[5].name == "B5" && seqText() == seqBefore, "in the pattern, Cmd+Shift+C on block 1 then Cmd+Shift+V on block 5: the same PASTE TO BLOCK" + sk);
                r.proc->history.undo(); ed.refreshAll();
                st.blockClip.reset();
                juce::String said; auto wasDone = lane.seqOps().onDone; lane.seqOps().onDone = [&] (const juce::String& m) { said = m; };
                lane.seqOps().select (2, 2); lane.seqOps().pasteToBlock();
                lane.seqOps().onDone = wasDone;
                check (said.contains ("NOTHING TO PASTE") && song.blocks[2].at (0, 0).note == 32, "nothing copied: it says so and changes nothing" + sk);
                prv::ui::menuHook() = saved;
                reset(); ed.setLane (true); pump (5);
                click (mark (2)); lane.keyPressed (K ('c', cmd, 0)); lane.seqOps().select (7, 7); lane.keyPressed (K ('v', cmd, 0)); pump (2);
                lane.seqOps().select (0, 0); lane.keyPressed (K ('d', cmd, 0)); pump (2);   // (two undo steps, for the check below)
            }
            // undo, twice: the song as it was (and redo brings them back)
            r.proc->history.undo(); r.proc->history.undo(); ed.refreshAll(); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2" && secText() == "0:INTRO 2:VERSE 5:CHORUS" && (int) song.blocks.size() == blocksBefore, "undo twice: the song, its sections and its blocks as they were (" + seqText() + ")" + sk);
            r.proc->history.redo(); ed.refreshAll(); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2 2 3 4", "redo: the paste is back (" + seqText() + ")" + sk);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            // duplicate, cut
            click (mark (5)); lane.keyPressed (K ('d', cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2 5 1 2" && secText() == "0:INTRO 2:VERSE 5:CHORUS 8:CHORUS", "duplicate CHORUS (" + seqText() + " | " + secText() + ")" + sk);
            lane.keyPressed (K ('x', cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 4 5 1 2" && secText() == "0:INTRO 2:VERSE 5:CHORUS" && (int) song.blocks.size() == blocksBefore, "cut the copy: gone from the song, every block still there" + sk);

            // PF-002: drag a highlighted section to a new place
            reset(); ed.setLane (true); pump (5);
            lane.scrollTo (0); pump (1);   // (Beta 3.1: the strip can now scroll one further, to the new-block cell)
            click (mark (5));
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

            // an instance removed is not a block deleted. (PB-002, Beta 3.1) Delete here takes the position out - never a note
            reset(); ed.setLane (true); pump (5);
            click (clip (4));
            lane.keyPressed (K (K::backspaceKey, cmd, 0)); pump (2);
            check (seqText() == "0 1 2 3 5 1 2" && (int) song.blocks.size() == 6 && song.blocks[4].lines == 24, "Cmd+Backspace on position 4: out of the song; block 4 still exists" + sk);
            {
                st.editMode = true;
                const int lenBefore = (int) song.sequence.size(), blocksBefore = (int) song.blocks.size();
                click (clip (2));
                const int b2 = song.sequence[2];
                r.proc->withLock ([&] { song.blocks[(size_t) b2].at (0, 0).note = 30; song.blocks[(size_t) b2].at (0, 0).instr = 1; });
                st.line = 0; st.track = 0; st.column = 0;
                lane.keyPressed (K (K::deleteKey)); pump (2);
                check ((int) song.sequence.size() == lenBefore - 1 && (int) song.blocks.size() == blocksBefore && song.blocks[(size_t) b2].at (0, 0).note == 30,
                       "Delete with the arranger clicked: that position out of the song; every block kept; the note under the pattern's cursor untouched" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check ((int) song.sequence.size() == lenBefore, "... one undo step puts the position back" + sk);
                // the real path: a click in a section gives it the keyboard, and the window's own key handler keeps the key there
                const auto inWin = ed.getLocalPoint (&lane, clip (2));
                ed.focusClicks.mouseDown (ev (lane, clip (2), left, clip (2)));
                check (st.focus == PaulaProcessor::FocusSection::Arranger, "a click in the ARRANGER: it has the keyboard" + sk);
                juce::ignoreUnused (inWin);
                ed.keyPressed (K ('q', juce::ModifierKeys(), 'q')); pump (2);
                check (song.blocks[(size_t) b2].at (0, 0).note == 30 && song.blocks[(size_t) b2].at (0, 0).instr == 1, "a note key with the ARRANGER focused: nothing written into the pattern" + sk);
                auto& bp = ed.blockPanel;
                const auto bpAt = juce::Point<float> (4.0f, (float) bp.getHeight() - 3.0f);
                ed.focusClicks.mouseDown (ev (bp, bpAt, left, bpAt));
                check (st.focus == PaulaProcessor::FocusSection::Block, "a click in the BLOCK section: it has the keyboard" + sk);
                juce::StringArray asked; std::function<void (int)> answer;
                auto savedHook = prv::ui::menuHook();
                prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked = names; answer = f; };
                ed.keyPressed (K (K::backspaceKey)); pump (2);
                check (song.blocks[(size_t) b2].at (0, 0).note == 30 && asked.size() == 2 && (int) song.blocks.size() == blocksBefore, "BLOCK section, the Mac's Delete key: the note stays; it asks before deleting the block" + sk);
                if (answer) answer (1);
                prv::ui::menuHook() = savedHook;
                ed.focusClicks.mouseDown (ev (ed.pattern, { 300.0f, 300.0f }, left, { 300.0f, 300.0f }));
                check (st.focus == PaulaProcessor::FocusSection::Page, "a click in the pattern: the keyboard is the pattern's again" + sk);
                r.proc->withLock ([&] { song.blocks[(size_t) b2].at (0, 0) = prv::Cell {}; });
                st.editMode = false;
            }

            // PG-003 / PG-004: a double-click on a section's name edits it there; capitals as typed; Esc leaves it
            reset(); ed.setLane (true); pump (5);
            lane.mouseDoubleClick (ev (lane, mark (2), left, mark (2), 2));
            auto* box = lane.nameBox();
            check (box != nullptr && box->isVisible() && box->getText() == "VERSE" && box->getParentComponent() == &lane && box->getX() >= (int) lane.columnRect (2).getX() - 1,
                   "double-click VERSE: its name in a box where it stands" + sk);
            if (box != nullptr) { box->setText ("the drop", true); pump (3); box->onReturnKey(); pump (2);
                                  check (secText() == "0:INTRO 2:The Drop 5:CHORUS", "typed \"the drop\": The Drop - each word's first letter capitalised (" + secText() + ")" + sk); }
            lane.mouseDoubleClick (ev (lane, mark (0), left, mark (0), 2));
            box = lane.nameBox();
            if (box != nullptr) { box->setText ("NOPE", true); box->onEscapeKey(); pump (2); }
            check (secText() == "0:INTRO 2:The Drop 5:CHORUS", "Esc: the name as it was (" + secText() + ")" + sk);
            r.proc->history.undo(); ed.refreshAll();
            check (secText() == "0:INTRO 2:VERSE 5:CHORUS", "the rename is one undo step" + sk);

            // ---- Beta 3.1 (owner: "dragging blocks to rearrange them does not work and selecting individual blocks is difficult")
            {
                auto dragTo = [&] (juce::Point<float> from, juce::Point<float> to)
                {
                    lane.mouseDown (ev (lane, from, left, from));
                    lane.mouseDrag (ev (lane, to, left, from, 1, true));
                    const int d = lane.dropPosition();
                    lane.mouseUp (ev (lane, to, juce::ModifierKeys(), from, 1, true)); pump (2);
                    return d;
                };
                auto before = [&] (int pos) { return juce::Point<float> (lane.columnRect (pos).getX() + 1.0f, clip (pos).y); };
                reset(); ed.setLane (true); pump (5); lane.scrollTo (0); pump (1);
                // one click on a clip: that position alone - also when a highlight was somewhere else, and inside one
                click (mark (2));
                click (clip (5));
                check (lane.seqOps().selStart() == 5 && lane.seqOps().selEnd() == 5 && st.seqPos == 5, "a highlight on VERSE, then one click on the clip at 5: position 5 alone" + sk);
                click (mark (2)); click (clip (3));
                check (lane.seqOps().selStart() == 3 && lane.seqOps().selEnd() == 3 && st.seqPos == 3, "one click on a clip inside the highlight: that position alone" + sk);
                click (head (4));
                check (lane.seqOps().selStart() == 4 && lane.seqOps().selEnd() == 4, "one click on a position's number: that position alone (Beta 3: the whole section)" + sk);
                // a clip that is NOT highlighted, pressed and dragged: it moves (Beta 3: a range was highlighted and nothing moved)
                click (clip (0));
                const int undo0 = r.proc->history.undoCount();
                const int d1 = dragTo (clip (5), before (2));
                check (d1 == 2 && seqText() == "0 1 5 2 3 4 1 2" && lane.seqOps().selStart() == 2 && lane.seqOps().selEnd() == 2 && r.proc->history.undoCount() == undo0 + 1,
                       "the clip at 5 pressed and dragged to before 2, nothing highlighted first: it moves (" + seqText() + "), stays selected, one undo step" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (seqText() == "0 1 2 3 4 5 1 2" && secText() == "0:INTRO 2:VERSE 5:CHORUS", "... undo: as it was" + sk);
                // the same block to the right, and to the end
                const int d2 = dragTo (clip (1), before (4));
                const bool right = d2 == 4 && seqText() == "0 2 3 1 4 5 1 2";
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (right, "the clip at 1 dragged to before 4: 0 2 3 1 4 5 1 2" + sk);
                // dropped on itself: nothing moves, no undo step
                const int undo1 = r.proc->history.undoCount();
                dragTo (clip (3), juce::Point<float> (lane.columnRect (3).getRight() - 2.0f, clip (3).y));
                check (seqText() == "0 1 2 3 4 5 1 2" && r.proc->history.undoCount() == undo1, "a clip dragged a little and let go on itself: nothing moves, no undo step" + sk);
                // a range: drag along the position numbers; then the whole highlight moved by dragging one of its clips
                lane.mouseDown (ev (lane, head (2), left, head (2)));
                lane.mouseDrag (ev (lane, head (4), left, head (2), 1, true));
                lane.mouseUp (ev (lane, head (4), juce::ModifierKeys(), head (2), 1, true)); pump (2);
                check (lane.seqOps().selStart() == 2 && lane.seqOps().selEnd() == 4 && seqText() == "0 1 2 3 4 5 1 2", "a drag along the position numbers 2 to 4: positions 2-4 highlighted, nothing moved" + sk);
                const int d3 = dragTo (clip (3), before (0));
                check (d3 == 0 && seqText() == "2 3 4 0 1 5 1 2" && lane.seqOps().selStart() == 0 && lane.seqOps().selEnd() == 2,
                       "one of the highlighted clips dragged to the start: all three move (" + seqText() + ") and stay highlighted" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                // shift-click still extends
                click (clip (1)); click (clip (3), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | shift));
                check (lane.seqOps().selStart() == 1 && lane.seqOps().selEnd() == 3, "click 1, shift-click 3: positions 1-3" + sk);
                // the SEQUENCE list: the same
                auto& sq = ed.sequence; auto& li = sq.list;
                reset(); pump (3);
                auto rowAt = [&] (int row, bool number) { const auto o = li.rowOrigin (row); return juce::Point<float> (o.x + (number ? li.grabX * 0.5f : li.grabX + 30.0f), o.y + li.rowHeight() * 0.5f); };
                auto listDrag = [&] (juce::Point<float> from, juce::Point<float> to)
                {
                    li.mouseDown (ev (li, from, left, from));
                    li.mouseDrag (ev (li, to, left, from, 1, true));
                    li.mouseUp (ev (li, to, juce::ModifierKeys(), from, 1, true)); pump (2);
                };
                // (the modern skins' list shows three rows at this window size: the test stays on rows 0-2)
                li.scrollBy (-1000); pump (1);
                li.mouseDown (ev (li, rowAt (0, false), left, rowAt (0, false))); li.mouseUp (ev (li, rowAt (0, false), juce::ModifierKeys(), rowAt (0, false))); pump (2);
                listDrag (rowAt (2, false), rowAt (0, false)); li.scrollBy (-1000);
                check (seqText() == "2 0 1 3 4 5 1 2", "SEQUENCE list: row 2 pressed on its name and dragged up to row 0, not highlighted first: it moves (" + seqText() + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2); li.scrollBy (-1000);
                listDrag (rowAt (0, true), rowAt (1, true)); li.scrollBy (-1000);
                check (seqText() == "0 1 2 3 4 5 1 2" && sq.editor().selStart() == 0 && sq.editor().selEnd() == 1, "... a drag begun on the position numbers, 0 to 1: highlighted, nothing moved (" + juce::String (sq.editor().selStart()) + "-" + juce::String (sq.editor().selEnd()) + ")" + sk);
                listDrag (rowAt (1, false), rowAt (2, false)); li.scrollBy (-1000);
                check (seqText() == "2 0 1 3 4 5 1 2", "... the highlight dragged by one of its rows to below row 2: both move (" + seqText() + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2); li.scrollBy (-1000);
                listDrag (rowAt (0, true), rowAt (1, true)); li.scrollBy (-1000);
                li.mouseDown (ev (li, rowAt (1, false), left, rowAt (1, false))); li.mouseUp (ev (li, rowAt (1, false), juce::ModifierKeys(), rowAt (1, false))); pump (2);
                check (sq.editor().selStart() == 1 && sq.editor().selEnd() == 1 && st.seqPos == 1, "... one click on a row inside the highlight: that position alone" + sk);
            }
            // ---- Beta 3.1: markers, block names and new blocks made in the ARRANGER
            {
                reset(); ed.setLane (true); pump (5);
                // a double-click in the marker row where no name stands: a NEW marker there (Beta 3 opened VERSE, the one before)
                lane.mouseDoubleClick (ev (lane, mark (3), left, mark (3), 2));
                auto* nb = lane.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText().isEmpty() && nb->getX() >= (int) lane.columnRect (3).getX() - 1,
                       "double-click the marker row at position 3 (inside VERSE, not on its name): an empty box there for a NEW marker" + sk);
                // typed a letter at a time: the capitals go in as they are typed
                if (nb != nullptr) { for (auto ch : juce::String ("the drop")) { nb->insertTextAtCaret (juce::String::charToString (ch)); pump (1); }
                                     check (nb->getText() == "The Drop", "typed t-h-e- -d-r-o-p: the box already shows The Drop (" + nb->getText() + ")" + sk);
                                     nb->onReturnKey(); pump (2); }
                check (secText() == "0:INTRO 2:VERSE 3:The Drop 5:CHORUS", "... a new marker at 3; VERSE keeps its name (" + secText() + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (secText() == "0:INTRO 2:VERSE 5:CHORUS", "... one undo step" + sk);
                // highlight a position inside VERSE, click the marker row over it: a marker for just that; VERSE carries on after
                click (clip (3));
                lane.seqOps().select (3, 3); pump (1);
                click (clip (3)); click (clip (3), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | shift));
                lane.seqOps().select (3, 4); pump (1);
                lane.mouseDown (ev (lane, mark (4), left, mark (4))); pump (2);
                nb = lane.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText().isEmpty(), "positions 3-4 highlighted, a click in the marker row over them: a box for the new marker" + sk);
                if (nb != nullptr) { nb->setText ("fill", true); nb->onReturnKey(); pump (2); }
                check (secText() == "0:INTRO 2:VERSE 3:Fill 5:CHORUS", "... Fill covers 3-4 (CHORUS already starts at 5) (" + secText() + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                // inside a longer marker: the new one covers the highlight, and the marker it was in carries on after it
                r.proc->withLock ([&] { song.sections = { { 0, "INTRO" }, { 2, "VERSE" } }; }); ed.refreshAll(); pump (2);
                lane.seqOps().select (3, 4); pump (1);
                lane.mouseDown (ev (lane, mark (3), left, mark (3))); pump (2);
                nb = lane.nameBox();
                if (nb != nullptr) { nb->setText ("stab", true); nb->onReturnKey(); pump (2); }
                check (secText() == "0:INTRO 2:VERSE 3:Stab 5:VERSE", "positions 3-4 highlighted inside VERSE (2 to the end): Stab covers them and VERSE carries on at 5 (" + secText() + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                const bool undone = secText() == "0:INTRO 2:VERSE";
                r.proc->withLock ([&] { song.sections = { { 0, "INTRO" }, { 2, "VERSE" }, { 5, "CHORUS" } }; }); ed.refreshAll(); pump (2);
                check (undone, "... one undo step for both" + sk);
                // the override: Backspace straight after an automatic capital - the name is then kept as typed
                lane.mouseDoubleClick (ev (lane, mark (3), left, mark (3), 2));
                nb = lane.nameBox();
                if (nb != nullptr)
                {
                    nb->insertTextAtCaret ("i"); pump (2);
                    const bool capped = nb->getText() == "I";
                    nb->deleteBackwards (false); pump (2);
                    for (auto ch : juce::String ("iPad mix")) { nb->insertTextAtCaret (juce::String::charToString (ch)); pump (1); }
                    check (capped && nb->getText() == "iPad mix", "i becomes I; Backspace, then \"iPad mix\": kept exactly as typed (" + nb->getText() + ")" + sk);
                    nb->onReturnKey(); pump (2);
                    check (secText() == "0:INTRO 2:VERSE 3:iPad mix 5:CHORUS", "... and stored that way (" + secText() + ")" + sk);
                    r.proc->history.undo(); ed.refreshAll(); pump (2);
                }
                // a word added to a name in capitals gets its capital too (Beta 3: not when the name already had capitals)
                lane.mouseDoubleClick (ev (lane, mark (2), left, mark (2), 2));
                nb = lane.nameBox();
                if (nb != nullptr)
                {
                    nb->setCaretPosition (nb->getTotalNumChars());
                    for (auto ch : juce::String (" two")) { nb->insertTextAtCaret (juce::String::charToString (ch)); pump (1); }
                    check (nb->getText() == "VERSE Two", "VERSE, then \" two\" typed: VERSE Two (" + nb->getText() + ")" + sk);
                    nb->onEscapeKey(); pump (2);
                }
                // a block's name: shown under the position number; a double-click on it (or on a clip) edits it there
                lane.mouseDoubleClick (ev (lane, clip (3), left, clip (3), 2));
                nb = lane.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText() == "B3" && nb->getParentComponent() == &lane, "double-click a clip at position 3: block 3's name in a box in the ARRANGER" + sk);
                if (nb != nullptr) { nb->setText ("rollout", true); nb->onReturnKey(); pump (2); }
                check (song.blocks[3].name == "Rollout", "typed \"rollout\": block 3 is Rollout (" + juce::String (song.blocks[3].name) + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (song.blocks[3].name == "B3", "... one undo step" + sk);
                // a new block, made in the ARRANGER: the + cell after the last position
                const int n0 = (int) song.sequence.size(), b0 = (int) song.blocks.size();
                lane.scrollTo (1000); pump (2);
                const auto cell = lane.newBlockCell();
                check (! cell.isEmpty(), "after the last position: the + cell" + sk);
                lane.mouseDown (ev (lane, cell.getCentre(), left, cell.getCentre())); lane.mouseUp (ev (lane, cell.getCentre(), juce::ModifierKeys(), cell.getCentre())); pump (2);
                check ((int) song.sequence.size() == n0 + 1 && (int) song.blocks.size() == b0 + 1 && song.sequence.back() == b0 && st.seqPos == n0,
                       "a click on it: a new empty block, played at the end of the song, selected" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check ((int) song.sequence.size() == n0 && (int) song.blocks.size() == b0, "... one undo step" + sk);
                // Home / End
                click (clip (lane.firstColumn()));
                lane.keyPressed (K (K::endKey)); pump (2);
                const bool atEnd = st.seqPos == n0 - 1;
                lane.keyPressed (K (K::homeKey)); pump (2);
                check (atEnd && st.seqPos == 0 && lane.firstColumn() == 0, "End: the last position; Home: the first" + sk);
            }
            // ---- Beta 3.1: the SEQUENCE list - a block's name and a marker's name edited in their row
            {
                reset(); pump (3);
                auto& sq = ed.sequence;
                const auto zone = sq.blockNameZone (3);
                const auto local = juce::Point<float> ((float) zone.getCentreX() - (float) sq.list.getX(), (float) zone.getCentreY() - (float) sq.list.getY());
                sq.list.mouseDoubleClick (ev (sq.list, local, left, local, 2)); pump (2);
                auto* nb = sq.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText() == "B3" && nb->getParentComponent() == &sq, "SEQUENCE list: a double-click on a block's name - the name in a box in its row" + sk);
                if (nb != nullptr) { nb->setText ("amen roll", true); nb->onReturnKey(); pump (2); }
                check (song.blocks[3].name == "Amen Roll", "typed \"amen roll\": block 3 is Amen Roll (" + juce::String (song.blocks[3].name) + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                sq.renameMarkerAtRow (2); pump (2);
                nb = sq.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText() == "VERSE", "a click on a marker in the list: its name in a box in the row (no dialog)" + sk);
                if (nb != nullptr) { nb->setText ("bridge", true); nb->onReturnKey(); pump (2); }
                check (secText() == "0:INTRO 2:Bridge 5:CHORUS", "typed \"bridge\": Bridge (" + secText() + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                // SONG VIEW is gone: its key isn't shown, and anything that asks for the page gets the ARRANGER
                ed.setLane (false); pump (2);
                ed.setView (PaulaProcessor::EditorState::View::Arrange); ed.refreshAll(); pump (3);
                check (! sq.arrangeBtn.isVisible() && st.view == PaulaProcessor::EditorState::View::Pattern && st.showLane && ! ed.arrange.isVisible(),
                       "no SONG VIEW key; asking for that page shows the pattern with the ARRANGER" + sk);
            }
            // PG-002: the block's name, a double-click on the Block Menu's title
            {
                auto& bp = ed.blockPanel;
                st.block = 3; ed.refreshAll(); pump (2);
                const auto ta = bp.titleArea().getCentre().toFloat();
                bp.mouseDoubleClick (ev (bp, ta, left, ta, 2));
                auto* nb = bp.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText() == "B3" && bp.getLocalBounds().contains (nb->getBounds()), "double-click the Block Menu's title: block 3's name in a box there" + sk);
                if (nb != nullptr) { nb->setText ("bass drop", true); nb->onReturnKey(); pump (2); }
                check (song.blocks[3].name == "Bass Drop", "typed \"bass drop\": block 3 is Bass Drop (" + juce::String (song.blocks[3].name) + ")" + sk);
                // PG-004: capitals of your own are kept as typed (the manual override)
                bp.renameBlock(); if (bp.nameBox() != nullptr) { bp.nameBox()->setText ("DnB INTRO v2", true); bp.nameBox()->onReturnKey(); pump (2); }
                check (song.blocks[3].name == "DnB INTRO v2", "typed \"DnB INTRO v2\": kept exactly as typed (" + juce::String (song.blocks[3].name) + ")" + sk);
                check (prv::ui::capitalisedName ("  deep  sub-bass (take 2) ", 40) == "Deep  Sub-Bass (Take 2)" && prv::ui::capitalisedName ("ALL CAPS", 40) == "ALL CAPS" && prv::ui::capitalisedName ("abcdefghij", 4) == "Abcd",
                       "the rule: first letters of words; your own capitals kept; cut to the length" + sk);
                check (prv::ui::shownName ("Bass Drop") == (skin == 21 ? juce::String ("Bass Drop") : juce::String ("BASS DROP")), "shown: the original skins and POLAR in capitals, MUTATOR as stored (" + prv::ui::shownName ("Bass Drop") + ")" + sk);
                r.proc->history.undo();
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
                for (auto* want : { "COPY", "CUT", "PASTE (NEW POSITIONS, THE SAME BLOCKS)", "PASTE TO BLOCK 004 (THE COPIED BLOCK'S CONTENTS INTO THIS ONE)", "DUPLICATE", "REMOVE FROM THE SONG (THE BLOCK STAYS)",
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
            ed.arrange.select (1, 1); ed.arrange.keyPressed (K ('c', cmd, 0)); ed.arrange.select (2, 2); ed.arrange.pasteBlockBtn.onClick(); pump (2);
            check (song.sequence.size() == 9 && song.blocks.size() == 7 && song.blocks[2].at (0, 0).note == 31 && song.blocks[2].name == "B2", "SONG VIEW, PASTE TO BLOCK: block 2 holds block 1's contents, still B2; nothing added (" + seqText() + ")" + sk);
            check (ed.arrange.newBtn.isVisible() && ed.arrange.pasteBlockBtn.isVisible() && ed.arrange.pasteBlockBtn.getWidth() > 40 && ed.arrange.getLocalBounds().contains (ed.arrange.pasteBlockBtn.getBounds()), "SONG VIEW has NEW BLOCK and PASTE TO BLOCK keys" + sk);
            ed.setView (V::Pattern); pump (2);
        }
    }

    // ---- Beta 3: PF-004 (full / half / quarter / eighth views, page navigation, scrollbar), PF-005 (page looping)
    static void pagedViews()
    {
        line ("P1. BLOCK VIEWS AND PAGE LOOPING (PF-004, PF-005)");
        using K = juce::KeyPress;
        for (int skin : { 0, 21, 22 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& pat = ed.pattern; auto& pl = r.proc->player;
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            auto setLines = [&] (int n) { r.proc->withLock ([&] { song.blocks[0].lines = n; }); st.block = 0; st.line = 0; st.view = PaulaProcessor::EditorState::View::Pattern; ed.refreshAll(); ed.resized(); pump (5); };
            setLines (64);
            const float usualPx = pat.fontPx(), usualRow = pat.rowH(); bool fullFits = true;
            check (pat.blockView() == 0 && ! pat.pagedView() && ed.blockPanel.getPageViewButton().isVisible() && ed.blockPanel.getPageViewButton().getButtonText() == "SCROLL"
                   && ed.blockPanel.getLocalBounds().contains (ed.blockPanel.getPageViewButton().getBounds()) && ! ed.blockPanel.getPageViewButton().getBounds().intersects (ed.blockPanel.getGridButton().getBounds()),
                   "a new set-up: the usual scrolling view; the VIEW key is in the Block panel's title bar, clear of GRID" + sk);
            // every view of a 64-line block: the page's lines all on screen, the rows filling the area, the text no larger than usual
            for (auto& [d, want] : { std::pair<int, int> { 1, 64 }, { 2, 32 }, { 4, 16 }, { 8, 8 } })
            {
                pat.setBlockView (d); ed.refreshAll(); pump (3); pat.updateView (false);
                const float used = (float) pat.pageLines() * pat.rowH(), area = pat.rowsArea();
                const bool fits = pat.pagedView() && pat.pageLines() == want && pat.pageCount() == d && used <= area + 0.5f;
                const bool fills = used >= area * 0.97f;   // (every view uses the height it has)
                const float minPx = skin >= 21 ? prv::ui::modern::live().s (0.74f) : 1.0f;
                const juce::String what = "VIEW " + prv::ui::PatternEditor::blockViewName (d) + ": " + juce::String (want) + " lines to a page; rows " + juce::String (pat.rowH(), 1) + " px (" + juce::String (used, 0) + " of " + juce::String (area, 0) + "), text " + juce::String (pat.fontPx(), 2) + " (usual " + juce::String (usualPx, 2) + ")";
                if (! pat.pagedView())
                {
                    // (too many lines for this window at the smallest text that can be read: it must scroll, the text at its smallest)
                    juce::ignoreUnused (minPx);
                    check (pat.pageLines() == want && pat.fontPx() == usualPx && pat.rowH() == usualRow && (float) want * pat.rowH() > area, what + " - DOESN'T FIT THIS WINDOW AT A SIZE THAT CAN BE READ: the usual size, scrolling, " + juce::String (pat.fullRows()) + " lines shown" + sk);
                    fullFits = fullFits && d != 1;
                }
                else check (fits && fills && pat.fontPx() <= usualPx * 2.0f + 0.001f && pat.fontPx() >= std::min (minPx, usualPx) - 0.001f, what + sk);
                check (ed.blockPanel.getPageViewButton().getButtonText() == "VIEW " + prv::ui::PatternEditor::blockViewName (d), "the VIEW key reads " + ed.blockPanel.getPageViewButton().getButtonText() + sk);
            }
            // pages: the view holds whole pages; the cursor crossing a page's end turns it; Page Down / Up; round the block
            pat.setBlockView (4); st.line = 0; ed.refreshAll(); pump (2); pat.updateView (false);
            st.line = 15; ed.refreshAll(); const float t0 = pat.getViewTop();
            pat.keyPressed (K (K::downKey)); pump (2); pat.updateView (false);
            check (t0 == 0.0f && st.line == 16 && pat.getViewTop() == 16.0f, "1/4: line 15 is on page 1; one line down, page 2 (view from line " + juce::String (pat.getViewTop(), 0) + ")" + sk);
            st.line = 21; ed.refreshAll();
            pat.keyPressed (K (K::pageDownKey)); pump (2); pat.updateView (false); const int l1 = st.line; const float v1 = pat.getViewTop();
            pat.keyPressed (K (K::pageDownKey)); pat.keyPressed (K (K::pageDownKey)); pump (2); pat.updateView (false); const int l2 = st.line;
            pat.keyPressed (K (K::pageUpKey)); pump (2); pat.updateView (false);
            check (l1 == 37 && v1 == 32.0f && l2 == 5 && st.line == 53 && pat.getViewTop() == 48.0f, "Page Down: the same place on the next page (21 > 37), round to the first (5); Page Up back to the last (53)" + sk);
            pat.viewDownBtn.onClick(); pump (2); pat.updateView (false);
            check (st.line == 5 && pat.getViewTop() == 0.0f, "the down arrow turns the page too" + sk);
            // the scrollbar: there when there is more block than is shown; a click on its lower part goes to that page
            const auto sb = pat.scrollBarRect();
            check (! sb.isEmpty() && sb.getHeight() > 50 && sb.getRight() <= (float) pat.getWidth() && sb.getY() >= pat.headerH() - 1.0f, "a scrollbar at the right of the rows (" + sb.toString() + ")" + sk);
            {
                const juce::Point<float> at (sb.getCentreX(), sb.getY() + sb.getHeight() * 0.62f);
                pat.mouseDown (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &pat, &pat, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false));
                pat.mouseUp (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys(), 0, 0, 0, 0, 0, &pat, &pat, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false));
                pump (2); pat.updateView (false);
                check (pat.pageOf (st.line) == 2 && pat.getViewTop() == 32.0f, "a click 62 % down the scrollbar: page 3 (line " + juce::String (st.line) + ")" + sk);
            }
            pat.setBlockView (1); pump (2); pat.updateView (false);
            check (pat.scrollBarRect().isEmpty() == fullFits, fullFits ? "FULL: nothing more to scroll to, no scrollbar" + sk : "FULL doesn't fit this window: it scrolls, with the scrollbar" + sk);
            // a block that isn't a whole number of pages; one too long to show whole at a size that can be read
            setLines (24); pat.setBlockView (8); pump (2); pat.updateView (false);
            check (pat.pageLines() == 3 && pat.pageCount() == 8 && pat.pagedView(), "24 lines in eighths: 3 lines to a page" + sk);
            setLines (20); pat.setBlockView (8); pump (2); pat.updateView (false);
            st.line = 19; ed.refreshAll(); pump (2); pat.updateView (false);
            check (pat.pageLines() == 3 && pat.pageCount() == 7 && pat.pageOf (19) == 6 && pat.getViewTop() == 18.0f, "20 lines in eighths: 7 pages of 3 lines, the last one short" + sk);
            setLines (256); pat.setBlockView (1); pump (2); pat.updateView (false);
            st.line = 200; ed.refreshAll(); pump (2); pat.updateView (false);
            check (! pat.pagedView() && pat.fullRows() < 256 && (float) st.line >= pat.getViewTop() && (float) st.line < pat.getViewTop() + (float) pat.fullRows() && ! pat.scrollBarRect().isEmpty(),
                   "256 lines, FULL: can't be shown whole at a size that can be read - it scrolls (" + juce::String (pat.fullRows()) + " lines shown, the cursor among them), with the scrollbar" + sk);
            // PF-005: LOOP PAGE - block play stays on the page shown; another page picked, the loop goes with it
            setLines (64); pat.setBlockView (4); st.line = 20; st.follow = true; ed.refreshAll(); pump (2); pat.updateView (false);
            st.loopOn = false; st.loopBlock = -1; st.pageLoop = false;
            pat.setLoopOn (true); pump (2); pat.updateView (false);
            check (st.pageLoop && st.loopOn && st.loopBlock == 0 && st.loopFrom == 16 && st.loopTo == 31, "LOOP with nothing marked, in a paged view: the page shown loops (lines " + juce::String (st.loopFrom) + "-" + juce::String (st.loopTo) + ")" + sk);
            pl.stop(); r.proc->withLock ([&] { pl.playBlock (0, 16); });
            int lo = 999, hi = -1; bool wrapped = false; int last = -1;
            for (int i = 0; i < 400; ++i) { r.play (1); const int ln = pl.playPos().line; lo = std::min (lo, ln); hi = std::max (hi, ln); if (last >= 0 && ln < last) wrapped = true; last = ln; }
            check (lo >= 16 && hi <= 31 && wrapped, "block play: the play line stays on lines 16-31 and comes round (" + juce::String (lo) + "-" + juce::String (hi) + ")" + sk);
            pat.gotoPage (3); pump (2); pat.updateView (false);
            check (st.loopFrom == 48 && st.loopTo == 63 && st.loopOn, "page 4 picked while it plays: the loop is lines 48-63" + sk);
            lo = 999; hi = -1; int settled = 0;
            for (int i = 0; i < 700; ++i) { r.play (1); const int ln = pl.playPos().line; if (ln >= 48) ++settled; if (settled > 40) { lo = std::min (lo, ln); hi = std::max (hi, ln); } }
            check (settled > 40 && lo >= 48 && hi <= 63, "... and the play line gets there and stays (" + juce::String (lo) + "-" + juce::String (hi) + ")" + sk);
            pl.stop();
            pat.setLoopOn (false); pump (2); pat.updateView (false);
            check (! st.pageLoop && ! st.loopOn, "LOOP off: the page loop is off" + sk);
            // (Beta 3.1) a page view doesn't change size as the cursor goes between the note and the FX columns, or along the tracks
            {
                auto ev = [&] (juce::Component& c, juce::Point<float> at, juce::ModifierKeys mods, juce::Point<float> down, int clicks = 1, bool dragged = false)
            { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, mods, 0, 0, 0, 0, 0, &c, &c, juce::Time::getCurrentTime(), down, juce::Time::getCurrentTime(), clicks, dragged); };
                const auto left = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier);
                setLines (64); pat.setBlockView (4); st.line = 20; st.track = 0; st.column = 0; ed.refreshAll(); pump (2); pat.updateView (false);
                pat.setLoopOn (true); pump (2);
                const float row0 = pat.rowH(), px0 = pat.fontPx(); const bool paged0 = pat.pagedView(); const int lines0 = pat.pageLines();
                bool same = paged0;
                for (int tr = 0; tr < 3; ++tr)
                    for (int col = 0; col < 7; ++col)
                    {
                        st.track = tr; st.column = col; ed.refreshAll(); pump (1); pat.updateView (false);
                        same = same && pat.rowH() == row0 && pat.fontPx() == px0 && pat.pagedView() && pat.pageLines() == lines0;
                    }
                check (same, "page loop on, the cursor moved over notes, instrument and FX columns of three tracks: the rows and the text never change size (row " + juce::String (row0, 2) + ")" + sk);
                pat.setLoopOn (false); st.track = 0; st.column = 0; pump (2);
                // the track banks: a bar over the pattern when there are more tracks than a page
                auto& bar = ed.getBankBar();
                const int ntWas = song.numTracks; const bool bigWas = st.fourTrackView;
                st.fourTrackView = false;
                r.proc->withLock ([&] { song.numTracks = 8; }); ed.refreshAll(); pump (2);
                const bool hidden8 = ! bar.isVisible();
                r.proc->withLock ([&] { song.numTracks = 16; }); st.track = 0; ed.refreshAll(); pump (2);
                // (POLAR, the owner's 16 CH / FULL, 14 Dec 2026: two keys more after the banks; the other skins: the two banks as before)
                const int banksWanted = prv::ui::modern::appliesTo (bar) && prv::ui::modern::live().polar() ? 4 : 2;
                check (hidden8 && bar.isVisible() && bar.banks() == banksWanted && bar.getBottom() <= pat.getY() && bar.getHeight() >= 20,
                       "8 tracks: no bank bar; 16 tracks: TRACKS 1-8 / 9-16 over the pattern" + juce::String (banksWanted == 4 ? " (POLAR: and 16 CH, FULL)" : "") + sk);
                bar.mouseDown (ev (bar, bar.bankRect (1).getCentre(), left, bar.bankRect (1).getCentre())); ed.refreshAll(); pump (2);
                check (pat.firstTrack() == 8 && st.track == 8, "a click on 9-16: tracks 9-16 shown" + sk);
                st.fourTrackView = true; ed.refreshAll(); pump (2);
                const bool four = bar.banks() == 4;
                bar.mouseDown (ev (bar, bar.bankRect (3).getCentre(), left, bar.bankRect (3).getCentre())); ed.refreshAll(); pump (2);
                const bool at13 = pat.firstTrack() == 12;
                bar.mouseDown (ev (bar, bar.bankRect (1).getCentre(), left, bar.bankRect (1).getCentre())); ed.refreshAll(); pump (2);
                check (four && at13 && pat.firstTrack() == 4, "BIG VIEW: 1-4, 5-8, 9-12, 13-16 - 13-16 picked directly, then 5-8" + sk);
                st.fourTrackView = bigWas; st.track = 0;
                r.proc->withLock ([&] { song.numTracks = ntWas; }); ed.refreshAll(); pump (2);
            }
            // back to SCROLL: the pattern is as it was
            pat.setBlockView (0); st.follow = false; ed.refreshAll(); pump (2); pat.updateView (false);
            check (pat.fontPx() == usualPx && pat.rowH() == usualRow && ! pat.pagedView(), "VIEW SCROLL: the usual text and row size again" + sk);
        }
    }

    // ---- Beta 3: PF-012 real-time FX command editing
    static void liveCommands()
    {
        line ("F1. REAL-TIME FX COMMAND EDITING (PF-012)");
        using K = juce::KeyPress;
        for (int skin : { 0, 21 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& pat = ed.pattern; auto& pl = r.proc->player;
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            r.proc->withLock ([&]
            {
                auto& b = song.blocks[0]; b.clear(); b.lines = 8;
                auto& c = b.at (0, 0); c.note = 37; c.instr = 1; c.cmd = 12; c.param = 0x40; c.cmd2 = 12; c.param2 = 0x40;   // (C40 in both columns: full volume)
            });
            for (int t = 1; t < prv::kMaxTracks; ++t) pl.mute[t] = true;
            st.block = 0; st.line = 0; st.track = 0; st.showFx2 = true; st.view = PaulaProcessor::EditorState::View::Pattern; ed.refreshAll(); ed.resized(); pump (5);
            auto peakOver = [&] (int blocks) { float pk = 0; juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi; for (int i = 0; i < blocks; ++i) { buf.clear(); r.proc->processBlock (buf, midi); pk = std::max (pk, buf.getMagnitude (0, 480)); } return pk; };
            pl.stop(); r.proc->withLock ([&] { pl.playBlock (0, 0); });
            const float loud = peakOver (150);
            // reopening an existing command shows what it holds; it is edited in place
            pat.openCommandMenu (0, 0, 1); pump (2);
            auto* pk = pat.commandMenu();
            check (pk != nullptr && pk->isVisible() && pk->value() == 0x40 && pk->live, "the command window reopened on C40 shows 40, and edits it in place" + sk);
            if (pk == nullptr) continue;
            const int undoBefore = r.proc->history.undoCount();
            pk->setValue (0x20); pk->setValue (0x08); pk->setValue (0x00); pump (2);
            check (song.blocks[0].at (0, 0).param == 0x00 && song.blocks[0].at (0, 0).cmd == 12 && pk->isVisible() && pl.isPlaying(), "three changes: the cell reads C00, the window is still open, the block still plays" + sk);
            check (r.proc->history.undoCount() == undoBefore + 1, "... as one undo step (" + juce::String (r.proc->history.undoCount() - undoBefore) + ")" + sk);
            r.proc->withLock ([&] { song.blocks[0].at (0, 0).param2 = 0x00; });   // (the second column would set it back to 40: see below)
            peakOver (160);                       // (to the note's next trigger and past it)
            const float quiet = peakOver (120);
            check (loud > 0.01f && quiet < loud * 0.15f && pl.isPlaying(), "heard on the next trigger, playback never restarted: peak " + juce::String (loud, 3) + " before, " + juce::String (quiet, 4) + " after" + sk);
            // Esc puts back what the cell held
            pk->keyPressed (K (K::escapeKey)); pump (2);
            check (song.blocks[0].at (0, 0).param == 0x40 && ! pk->isVisible(), "Esc: the cell is C40 again, the window closed" + sk);
            // the second effect column, kept with Return; then undo
            r.proc->withLock ([&] { song.blocks[0].at (0, 0).param2 = 0x40; });
            pat.openCommandMenu (0, 0, 2); pump (2);
            check (pk->value() == 0x40 && pk->live, "the second effect column's command reopens with its value too" + sk);
            pk->setValue (0x10); pump (2);
            const bool wrote2 = song.blocks[0].at (0, 0).param2 == 0x10 && song.blocks[0].at (0, 0).param == 0x40;
            pk->keyPressed (K (K::returnKey)); pump (2);
            check (wrote2 && song.blocks[0].at (0, 0).param2 == 0x10 && ! pk->isVisible(), "column 2 changed in place (the first column untouched), kept with Return" + sk);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            check (song.blocks[0].at (0, 0).param2 == 0x40, "undo: column 2 is C40 again - one step for the visit" + sk);
            // an empty cell is not written while the list is browsed: only INSERT writes it
            pat.openCommandMenu (3, 0, 1); pump (2);
            pk->select (5); pk->setValue (0x33); pump (2);
            check (! pk->live && song.blocks[0].at (3, 0).cmd == 0 && song.blocks[0].at (3, 0).param == 0, "an empty cell: browsing the list writes nothing until INSERT" + sk);
            pk->keyPressed (K (K::escapeKey)); pump (2);
            pl.stop();
            // (Beta 3.1) a double-click on an existing FX command opens its editor on that command with its value
            {
                auto ev = [&] (juce::Component& c, juce::Point<float> at, juce::ModifierKeys mods, juce::Point<float> down, int clicks = 1, bool dragged = false)
            { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, mods, 0, 0, 0, 0, 0, &c, &c, juce::Time::getCurrentTime(), down, juce::Time::getCurrentTime(), clicks, dragged); };
                const auto left = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier);
                r.proc->withLock ([&] { auto& c = song.blocks[0].at (0, 0); c.cmd = 12; c.param = 0x40; });
                st.line = 0; st.track = 0; st.column = 0; ed.refreshAll(); pump (2); pat.updateView (false);
                juce::Point<float> at; bool found = false;
                for (float y = 0; y < (float) pat.getHeight() && ! found; y += 3.0f)
                    for (float x = 0; x < (float) pat.getWidth() && ! found; x += 3.0f)
                    { int l = 0, t = 0, c = 0; if (pat.cellAt ({ x, y }, l, t, c) && l == 0 && t == 0 && pat.groupOfColumn (c) == 1) { at = { x + 1.0f, y + 1.0f }; found = true; } }
                pat.mouseDoubleClick (ev (pat, at, left, at, 2)); pump (2);
                check (found && pk->isVisible() && pk->value() == 0x40 && pk->live, "double-click on C40 in the pattern: its editor opens on that command, showing 40, edited in place" + sk);
                pk->setValue (0x18); pump (2);
                const bool heard = song.blocks[0].at (0, 0).param == 0x18;
                pk->keyPressed (K (K::escapeKey)); pump (2);
                check (heard && song.blocks[0].at (0, 0).param == 0x40 && ! pk->isVisible(), "... a change is written as it is made; Esc puts C40 back" + sk);
            }
        }
    }

    // ---- Beta 3: PG-010, PF-011, PG-006 (instrument and song names), PF-016, PF-010
    static void instrumentsAndPurge()
    {
        line ("I1. INSTRUMENT LOADING, SYNTH PRESETS, NAMES IN PLACE, PURGE UNUSED BLOCKS, THE NAME (PG-010, PF-011, PG-006, PF-016, PF-010)");
        using K = juce::KeyPress;
        using V = PaulaProcessor::EditorState::View;
        for (int skin : { 0, 21 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& ip = ed.instruments;
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            auto ev = [&] (juce::Component& c, juce::Point<float> at, int clicks) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &c, &c, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), clicks, false); };
            st.view = V::Pattern; st.instrument = 0; ed.refreshAll(); ed.resized(); pump (5);
            // PG-010: LOAD opens the sample browser (not the WHAT KIND? list); MORE is there in every skin with SAVE / LOAD INSTRUMENT
            ip.loadBtn.onClick(); pump (5);
            check (st.view == V::Browser && ! ed.choice.isVisible(), "LOAD: straight to the sample browser" + sk);
            check (ed.loadTab[0].isVisible() && ed.loadTab[1].isVisible() && ed.loadTab[2].isVisible(), "... with its tabs on to SYNTHS and VST / AU" + sk);
            ed.setView (V::Pattern); pump (3);
            juce::StringArray more; for (auto& [n, f] : ip.moreItems()) more.add (n);
            check (ip.moreBtn.isVisible() && ip.getLocalBounds().contains (ip.moreBtn.getBounds()) && ip.moreBtn.getWidth() > 30 && ! ip.moreBtn.getBounds().intersects (ip.loadBtn.getBounds())
                   && more.contains ("SAVE INSTRUMENT...") && more[1].startsWith ("LOAD INSTRUMENT") && more.contains ("CLEAR") && more[2].startsWith ("NAME"),
                   "MORE is on the panel: SAVE INSTRUMENT, LOAD INSTRUMENT, NAME, CLEAR (" + juce::String (more.size()) + " lines)" + sk);
            {
                auto saved = prv::ui::menuHook(); juce::StringArray got;
                prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)>) { got = names; };
                ip.showInstrumentMenu (0);
                prv::ui::menuHook() = saved;
                bool kinds = false, sv = false, ld = false; for (auto& g : got) { kinds = kinds || g.startsWith ("OPEN / LOAD: WHAT KIND?"); sv = sv || g == "SAVE INSTRUMENT..."; ld = ld || g == "LOAD INSTRUMENT..."; }
                check (kinds && sv && ld, "right-click an instrument: the WHAT KIND? list (what LOAD used to open), SAVE and LOAD INSTRUMENT" + sk);
                ip.moreItems().back().second(); pump (3);
                check (ed.choice.isVisible(), "... and it opens the list" + sk);
                ed.choice.setVisible (false); pump (2);
            }
            // save an instrument and load it into another slot: the same sound
            {
                const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("tt_ui2_inst_" + juce::String (skin)); dir.deleteRecursively(); dir.createDirectory();
                prv::setInstrumentFolder (dir);
                const auto was = song.instruments[0];
                const bool savedOk = ip.saveInstrument (0, "test kick");
                const auto f = dir.getChildFile (juce::String ("TEST KICK") + prv::kInstrumentExt);
                const bool loadedOk = f.existsAsFile() && ip.loadInstrument (9, f);
                check (savedOk && loadedOk && song.instruments[9].data == was.data && song.instruments[9].volume == was.volume, "SAVE INSTRUMENT, then LOAD INSTRUMENT into slot 0A: the same sample and settings" + sk);
                prv::setInstrumentFolder ({}); dir.deleteRecursively();
            }
            // PF-018 (checkpoint 3): BACK on the plug-in's page returns to the page it was opened from, and BACK on the
            // EQ / FX page returns to the instrument page it was opened from
            {
                const int instrWas = st.instrument;
                ed.setView (V::Mixer); pump (3);
                ed.setView (V::Synth); pump (3);
                const bool onSynth = st.view == V::Synth;
                if (ed.synthPage.backBtn.onClick) ed.synthPage.backBtn.onClick(); pump (3);
                check (onSynth && st.view == V::Mixer, "PF-018: BACK on the plug-in page, opened from the mixer, returns to the mixer" + sk);
                ed.setView (V::SampleEdit); pump (3);
                ed.setView (V::Synth); pump (2);
                ed.setView (V::Params); pump (2);          // (moving between the instrument's own pages must not change where BACK goes)
                ed.setView (V::Synth); pump (2);
                if (ed.synthPage.backBtn.onClick) ed.synthPage.backBtn.onClick(); pump (3);
                check (st.view == V::SampleEdit, "PF-018: ... opened from the sample page, through PARAMS and back: BACK returns to the sample page" + sk);
                ed.setView (V::Synth); pump (2);
                if (ed.synthPage.onOpenEqFx) ed.synthPage.onOpenEqFx(); pump (3);
                const bool onFx = st.view == V::Mixer;
                ed.mixer.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (3);   // (Esc is the page's BACK)
                check (onFx && st.view == V::Synth, "PF-018: BACK on the EQ / FX page, opened from the plug-in page, returns to the plug-in page" + sk);
                ed.setView (V::Params); pump (2);
                if (ed.params.onOpenEqFx) ed.params.onOpenEqFx(); pump (3);
                ed.mixer.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (3);   // (Esc is the page's BACK)
                check (st.view == V::Params, "PF-018: ... opened from PARAMS, returns to PARAMS" + sk);
                st.instrument = instrWas; ed.setView (V::Pattern); ed.refreshAll(); pump (3);
            }
            // PF-011: a built-in synth's settings saved as MY PRESET come back whole (its own words too), and as a file
            {
                const auto before = prv::ui::synthpresets::all();
                r.proc->withLock ([&] { prv::makeBuiltin (song.instruments[5], prv::kHelixKey); });
                st.instrument = 5; ed.refreshAll(); ed.setView (V::Engine); pump (5);
                auto vals = prv::readBuiltinState (song.instruments[5]);
                for (size_t i = 0; i < vals.size(); i += 3) vals[i] = prv::builtinParams (prv::kHelixKey)[i].toValue (0.37f + 0.011f * (float) (i % 7));
                r.proc->withLock ([&] { prv::writeBuiltinState (song.instruments[5], vals); prv::setBuiltinText (song.instruments[5], prv::kHelixTableA, "MY-TABLE-ID"); });
                const auto savedVals = prv::readBuiltinState (song.instruments[5]);
                ed.enginePage.savePreset ("ui2 test");
                const auto mine = prv::ui::synthpresets::mine (prv::kHelixKey);
                const prv::ui::synthpresets::Preset* pr = nullptr; for (auto& p : mine) if (p.name == "UI2 TEST") pr = &p;
                check (pr != nullptr && pr->values == savedVals && ! pr->state.empty(), "SAVE AS MY PRESET: kept with every control and the synth's whole settings block" + sk);
                ed.enginePage.loadPreset (prv::helixPresetName (0), prv::helixPreset (0)); pump (2);
                const bool factoryOk = prv::readBuiltinState (song.instruments[5]) == prv::helixPreset (0) && prv::builtinText (song.instruments[5], prv::kHelixTableA).empty();
                if (pr != nullptr) ed.enginePage.loadPreset (pr->name, pr->values, pr->state); pump (2);
                check (factoryOk && prv::readBuiltinState (song.instruments[5]) == savedVals && prv::builtinText (song.instruments[5], prv::kHelixTableA) == "MY-TABLE-ID",
                       "a factory preset loads as before; MY PRESET brings back every control and its own table" + sk);
                r.proc->history.undo(); pump (2);
                check (prv::readBuiltinState (song.instruments[5]) == prv::helixPreset (0), "loading a preset is one undo step" + sk);
                // as a file: exported, then imported (into MY PRESETS, and loaded)
                const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("tt_ui2_" + juce::String (skin) + prv::ui::synthpresets::kPresetExt); f.deleteFile();
                r.proc->history.redo(); pump (2);
                const bool exported = ed.enginePage.exportPreset (f);
                const auto text = f.loadFileAsString();
                prv::ui::synthpresets::remove (prv::kHelixKey, "UI2 TEST");
                ed.enginePage.loadPreset (prv::helixPresetName (1), prv::helixPreset (1)); pump (2);
                const bool imported = ed.enginePage.importPreset (f);
                bool back = false; for (auto& p : prv::ui::synthpresets::mine (prv::kHelixKey)) back = back || p.name == f.getFileNameWithoutExtension().toUpperCase().toStdString();
                check (exported && text.contains ("twisted-tracker-synth-preset") && text.contains ("\"synth\"") && text.contains ("controls") && imported && back
                       && prv::readBuiltinState (song.instruments[5]) == savedVals && prv::builtinText (song.instruments[5], prv::kHelixTableA) == "MY-TABLE-ID",
                       "EXPORT to a preset file, IMPORT it: one of MY PRESETS again, loaded with every control and its table" + sk);
                juce::File junk = f.getSiblingFile ("tt_junk.ttpreset"); junk.replaceWithText ("{\"format\":\"something else\"}");
                const auto valsNow = prv::readBuiltinState (song.instruments[5]);
                check (! ed.enginePage.importPreset (junk) && prv::readBuiltinState (song.instruments[5]) == valsNow, "a file that isn't a preset: refused, nothing changed" + sk);
                f.deleteFile(); junk.deleteFile();
                // (Beta 3.1, PF-011) the preset control: the name shown, < and > through the synth's own and yours, save
                {
                    auto& ep = ed.enginePage;
                    ep.savePreset ("ui2 test"); pump (1);
                    ep.loadPreset (prv::helixPresetName (0), prv::helixPreset (0)); pump (2);
                    const auto list = ep.presetList();
                    int mineAt = -1; for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].mine && list[(size_t) i].name == "UI2 TEST") mineAt = i;
                    check (ep.currentPreset() == 0 && ep.presetLabel() == juce::String (prv::helixPresetName (0)) && ! ep.presetEdited() && ep.prevPresetBtn.isVisible() && ep.nextPresetBtn.isVisible()
                               && ep.prevPresetBtn.getRight() <= ep.presetsBtn.getX() && ep.presetsBtn.getRight() <= ep.nextPresetBtn.getX() && mineAt >= 2 && ! list[0].mine,
                           "the preset control: < NAME > in the title row, showing " + ep.presetLabel() + "; the synth's own presets first, then yours" + sk);
                    const int undoB = r.proc->history.undoCount();
                    ep.nextPresetBtn.onClick(); pump (2);
                    const bool second = ep.currentPreset() == 1 && prv::readBuiltinState (song.instruments[5]) == prv::readBuiltinState ([&] { prv::Instrument t; prv::makeBuiltin (t, prv::kHelixKey); prv::writeBuiltinState (t, prv::helixPreset (1)); return t; }());
                    ep.nextPresetBtn.onClick(); pump (2);
                    check (second && ep.currentPreset() == 2 && r.proc->history.undoCount() == undoB + 1, ">: the next preset, in the synth at once; > again: the one after - one undo step for the run (" + juce::String (r.proc->history.undoCount() - undoB) + ")" + sk);
                    ep.prevPresetBtn.onClick(); ep.prevPresetBtn.onClick(); ep.prevPresetBtn.onClick(); pump (2);
                    check (ep.currentPreset() == (int) list.size() - 1, "< three times from the third: round the start to the last of yours" + sk);
                    // one of yours loaded and changed: the name is starred; SAVE PRESET writes over it
                    ep.loadPreset (list[(size_t) mineAt].name, list[(size_t) mineAt].values, list[(size_t) mineAt].state); pump (2);
                    auto v2 = prv::readBuiltinState (song.instruments[5]); v2[0] = prv::builtinParams (prv::kHelixKey)[0].toValue (0.91f);
                    r.proc->withLock ([&] { prv::writeBuiltinState (song.instruments[5], v2); });
                    const auto held = prv::readBuiltinState (song.instruments[5]);
                    const bool starred = ep.presetEdited() && ep.presetLabel() == "MY UI2 TEST *";
                    ep.savePresetHere(); pump (2);
                    const auto mine2 = prv::ui::synthpresets::mine (prv::kHelixKey);
                    bool wrote = false; for (auto& p : mine2) if (p.name == "UI2 TEST") wrote = p.values == held;
                    check (starred && wrote && ! ep.presetEdited() && ep.presetLabel() == "MY UI2 TEST", "one of yours changed: MY UI2 TEST *; SAVE PRESET writes over it and the star goes" + sk);
                }
                prv::ui::synthpresets::store (before);   // (this computer's own presets as they were)
                ed.setView (V::Pattern); pump (3);
            }
            // PG-006: an instrument's name typed in its row; the song's name typed where it is shown
            {
                st.instrument = 0; ed.refreshAll(); ed.resized(); pump (5);
                const auto was = song.instruments[0].name;
                const auto zone = ip.nameZone (0);
                ip.list.onDoubleClickAt (0, (float) zone.getCentreX() - (float) ip.list.getX() - ip.list.rowOrigin (0).x); pump (2);
                auto* nb = ip.nameBox();
                check (nb != nullptr && nb->isVisible() && nb->getText() == juce::String (was) && ip.list.getBounds().expanded (2).contains (nb->getBounds().getCentre()), "double-click an instrument's name: a box in its row holding the name" + sk);
                if (nb != nullptr) { nb->setText ("deep sub", true); nb->onReturnKey(); pump (2); }
                check (song.instruments[0].name == "Deep Sub", "typed \"deep sub\": instrument 01 is Deep Sub" + sk);
                r.proc->history.undo(); pump (2);
                check (song.instruments[0].name == was, "one undo step" + sk);
                const auto viewBefore = st.view;
                ip.list.onDoubleClickAt (0, 2.0f); pump (3);
                check (st.view != viewBefore && (ip.nameBox() == nullptr || ! ip.nameBox()->isVisible()), "a double-click on its number still opens the instrument" + sk);
                ed.setView (V::Pattern); pump (3);
                ip.nameBtn.onClick(); pump (2);
                check (ip.nameBox() != nullptr && ip.nameBox()->isVisible(), "NAME... (MORE, Cmd+R, the right-click) edits in the row too" + sk);
                if (ip.nameBox() != nullptr) ip.nameBox()->onEscapeKey(); pump (2);
                // the song
                st.currentFile = {}; r.proc->withLock ([&] { song.name = "AMEN DREAD"; }); ed.resized(); ed.repaint(); pump (5);
                { juce::Image img (juce::Image::RGB, ed.getWidth(), ed.getHeight(), true); juce::Graphics g (img); ed.paintEntireComponent (g, false); }   // (the title is laid out when drawn)
                ed.renameSongInPlace(); pump (2);
                auto* sb = ed.songNameEdit.get();
                check (sb != nullptr && sb->isVisible() && sb->getText() == "AMEN DREAD" && sb->getY() < ed.getHeight() / 8, "the song's name opens in a box in the title area" + sk);
                if (sb != nullptr) { sb->setText ("night bus", true); sb->onReturnKey(); pump (2); }
                check (song.name == "Night Bus", "typed \"night bus\": the (unsaved) song is Night Bus" + sk);
                // a track's name, typed in its header; saved in the song (file version 38) and read back; one undo step
                st.view = V::Pattern; ed.refreshAll(); ed.resized(); pump (3);
                auto& pat = ed.pattern;
                const auto verBefore = prv::songFileVersion (prv::writeSong (song).getData(), prv::writeSong (song).getSize());
                const auto tr = pat.trackNameRect (2).getCentre().toFloat();
                pat.mouseDoubleClick (ev (pat, tr, 2)); pump (2);
                auto* tb = pat.trackNameEdit.get();
                check (tb != nullptr && tb->isVisible() && tb->getText().isEmpty() && tb->getBounds().getCentreY() < (int) pat.headerH(), "double-click track 3's name: a box in its header" + sk);
                juce::String said; auto wasStatus = pat.onStatus; pat.onStatus = [&] (const juce::String& m) { said = m; };
                if (tb != nullptr) { tb->setText ("sub bass", true); tb->onReturnKey(); pump (2); }
                pat.onStatus = wasStatus;
                const auto mb = prv::writeSong (song);
                auto backHeld = std::make_unique<prv::Song>(); auto& back = *backHeld; juce::String err;
                const bool read = prv::readSong (mb.getData(), mb.getSize(), back, err);
                check (song.trackNames[2] == "Sub Bass" && verBefore == 37 && prv::songFileVersion (mb.getData(), mb.getSize()) == 38 && read && back.trackNames[2] == "Sub Bass" && back.trackNames[0].empty(),
                       "typed \"sub bass\": track 3 is Sub Bass; the song now saves as file version 38 and reads back with the name" + sk);
                check (said.contains ("WON'T OPEN IN BETA 1 OR BETA 2"), "the first track name says what it means for earlier betas (" + said.fromFirstOccurrenceOf (" - ", false, false) + ")" + sk);
                r.proc->history.undo(); pump (2);
                const auto mb2 = prv::writeSong (song);
                check (song.trackNames[2].empty() && prv::songFileVersion (mb2.getData(), mb2.getSize()) == 37, "undo: no track name, and the song saves as version 37 again" + sk);
                pat.mouseDoubleClick (ev (pat, juce::Point<float> (tr.x, pat.headerRect (2).getBottom() - 2.0f), 2)); pump (2);
                check (pat.trackNameEdit == nullptr || ! pat.trackNameEdit->isVisible() || skin >= 21, "a double-click lower in the header (the pan) is still the pan's" + sk);
                if (pat.trackNameEdit != nullptr && pat.trackNameEdit->isVisible()) pat.trackNameEdit->onEscapeKey();
            }
            // PF-016: PURGE UNUSED BLOCKS - preview, confirmation, one undo step, the song the same, save and reopen
            {
                r.proc->withLock ([&]
                {
                    song.blocks.resize (8);
                    for (int b = 0; b < 8; ++b) { auto& blk = song.blocks[(size_t) b]; blk.clear(); blk.lanes.clear(); blk.lines = 16 + b; blk.name = b == 6 ? "" : "B" + std::to_string (b); if (b != 6) { blk.at (0, 0).note = (uint8_t) (40 + b); blk.at (0, 0).instr = 1; } }
                    song.sequence = { 1, 3, 1, 7 };
                    song.sections = { { 0, "A" }, { 2, "B" } };
                    for (auto& in : song.instruments) in.phrases.clear();
                    prv::Phrase ph; ph.block = 5; song.instruments[2].phrases.push_back (ph);
                });
                st.seqPos = 3; st.block = 7; st.seqAnchor = st.seqSelCursor = -1; ed.refreshAll(); pump (3);
                auto plays = [&] { juce::String t; for (int b : song.sequence) t << juce::String (song.blocks[(size_t) b].name) << ":" << song.blocks[(size_t) b].lines << " "; t << "| phrase " << juce::String (song.blocks[(size_t) song.instruments[2].phrases[0].block].name); return t; };
                const auto before = plays();
                auto saved = prv::ui::menuHook(); juce::StringArray asked; juce::String title; std::function<void (int)> answer;
                prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)> f) { title = t; asked = names; answer = f; };
                ed.blockPanel.purgeUnusedBlocks(); pump (2);
                check (title.contains ("4 OF THE 8 BLOCKS") && title.contains ("000 B0 (HAS NOTES)") && title.contains ("006 (EMPTY)") && ! title.contains ("005") && asked.size() == 3 && asked[0].startsWith ("DELETE THESE 4 BLOCKS") && asked[1].contains ("ONLY THE 1 EMPTY ONE") && asked[2].startsWith ("CANCEL") && song.blocks.size() == 8,
                       "the preview names the 4 blocks nothing plays (the phrase's block is not one), and asks; nothing deleted yet (" + title.fromFirstOccurrenceOf (": ", false, false) + ")" + sk);
                if (answer) answer (2); pump (2);
                check (song.blocks.size() == 8, "CANCEL: nothing deleted" + sk);
                ed.blockPanel.purgeUnusedBlocks(); if (answer) answer (1); pump (2);
                check (song.blocks.size() == 7 && plays() == before && prv::checkBlockReferences (song).empty(), "only the empty one: 7 blocks, the song plays the same" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (song.blocks.size() == 8 && plays() == before && song.instruments[2].phrases[0].block == 5, "undo: 8 blocks again, the phrase on block 5 again" + sk);
                ed.blockPanel.purgeUnusedBlocks(); if (answer) answer (0); pump (2);
                const bool done = song.blocks.size() == 4 && plays() == before && prv::checkBlockReferences (song).empty() && song.sequence == std::vector<int> ({ 0, 1, 0, 3 }) && song.instruments[2].phrases[0].block == 2 && st.block == 3 && song.sections.size() == 2;
                check (done, "all 4: blocks 000-003 left, positions and the phrase renumbered (" + plays() + "), the block being edited followed" + sk);
                // save, reopen: the same song
                {
                    const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("tt_ui2_purge_" + juce::String (skin) + ".prv"); f.deleteFile();
                    juce::String err; juce::StringArray notes; auto backHeld = std::make_unique<prv::Song>(); auto& back = *backHeld;
                    const bool wrote = f.replaceWithData (prv::writeSong (song).getData(), prv::writeSong (song).getSize()), read = wrote && prv::loadSongFile (f, back, err, notes);
                    juce::String t; if (read) { for (int b : back.sequence) t << juce::String (back.blocks[(size_t) b].name) << ":" << back.blocks[(size_t) b].lines << " "; t << "| phrase " << juce::String (back.blocks[(size_t) back.instruments[2].phrases[0].block].name); }
                    check (read && back.blocks.size() == 4 && t == before && prv::checkBlockReferences (back).empty(), "saved and reopened: 4 blocks, the same song (" + err + ")" + sk);
                    f.deleteFile();
                }
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                const bool undone = song.blocks.size() == 8 && plays() == before && song.instruments[2].phrases[0].block == 5 && song.sequence == std::vector<int> ({ 1, 3, 1, 7 });
                r.proc->history.redo(); ed.refreshAll(); pump (2);
                check (undone && song.blocks.size() == 4 && plays() == before && song.instruments[2].phrases[0].block == 2, "undo: all 8 back with every reference; redo: purged again" + sk);
                // nothing unused: says so; playing: refused
                juce::String said; ed.blockPanel.onStatus = [&] (const juce::String& m) { said = m; };
                title.clear(); ed.blockPanel.purgeUnusedBlocks(); pump (2);
                check (title.isEmpty() && said.startsWith ("NO UNUSED BLOCKS"), "nothing unused: it says so" + sk);
                r.proc->history.undo(); ed.refreshAll();
                r.proc->withLock ([&] { r.proc->player.playSong (0, 0); }); r.play (2);
                ed.blockPanel.purgeUnusedBlocks(); const bool refused = said.contains ("STOP PLAYBACK FIRST") && ed.blockPanel.applyPurge (false) == 0 && song.blocks.size() == 8;
                r.proc->player.stop();
                check (refused, "while the song plays: refused (stop first), nothing changed" + sk);
                ed.blockPanel.onStatus = [&ed] (const juce::String& m) { ed.setStatus (m); };
                prv::ui::menuHook() = saved;
            }
            // PF-015: PURGE UNUSED INSTRUMENTS - preview, cancel, one undo step, every reference follows, save and reopen
            {
                r.proc->withLock ([&]
                {
                    song.blocks.resize (1); auto& blk = song.blocks[0]; blk.clear(); blk.lanes.clear(); blk.lines = 16; blk.name = "P";
                    song.sequence = { 0 }; song.sections.clear();
                    for (auto& in : song.instruments) in = prv::Instrument();
                    auto make = [&] (int i, const char* name) { auto& in = song.instruments[(size_t) i]; in.name = name; in.data.assign (64, (int16_t) (i * 100)); };
                    make (0, "Old Break"); make (1, "Kick"); make (2, "Spare"); make (3, "Lead"); make (5, "Tab"); make (6, "Pad");
                    song.instruments[3].pluginState = { 9, 8, 7 };                     // (its plug-in's saved settings go with it)
                    blk.at (0, 0).note = 40; blk.at (0, 0).instr = 2;                  // Kick
                    blk.at (4, 1).note = 52; blk.at (4, 1).instr = 4;                  // Lead...
                    blk.at (4, 1).cmd = prv::kCmdTable; blk.at (4, 1).param = 6;       // ...with Tab's TABLE ($06)
                    blk.at (8, 0).cmd = 12; blk.at (8, 0).param = 6;                   // (a volume that happens to be 06: not a reference)
                    prv::AutoLane lane; lane.target = prv::kAutoInstrumentBase + 3; lane.param = 1; lane.points.push_back ({ 1.0f, 0.5f }); blk.lanes.push_back (lane);
                });
                st.seqPos = 0; st.block = 0; st.instrument = 3; ed.refreshAll(); pump (3);
                auto shape = [&] (const prv::Song& sg)
                {
                    juce::String t; const auto& b = sg.blocks[0];
                    auto nm = [&] (int number) { return number >= 1 && number <= prv::kMaxInstruments ? juce::String (sg.instruments[(size_t) number - 1].name) : juce::String ("-"); };
                    t << nm (b.at (0, 0).instr) << " " << nm (b.at (4, 1).instr) << " $" << nm (b.at (4, 1).param) << " vol" << (int) b.at (8, 0).param;
                    for (const auto& l : b.lanes) if (l.target >= prv::kAutoInstrumentBase && l.target < prv::kAutoInstrumentBase + prv::kMaxInstruments) t << " lane>" << nm (l.target - prv::kAutoInstrumentBase + 1);
                    for (const auto& in : sg.instruments) if (! in.pluginState.empty()) t << " state@" << juce::String (in.name) << ":" << (int) in.pluginState.size();
                    return t;
                };
                const auto plan = prv::planInstrumentPurge (song);
                const auto before = shape (song);
                auto saved = prv::ui::menuHook(); juce::StringArray asked; juce::String title; std::function<void (int)> answer;
                prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)> f) { title = t; asked = names; answer = f; };
                juce::String said; auto wasStatus = ed.instruments.status; ed.instruments.status = [&] (const juce::String& m) { said = m; };
                ed.instruments.purgeUnusedInstruments(); pump (2);
                check (plan.unused == std::vector<int> ({ 0, 2, 6 }) && plan.kept == 3 && title.contains ("NOTHING PLAYS 3 INSTRUMENTS: 01 OLD BREAK, 03 SPARE, 07 PAD") && title.contains ("3 INSTRUMENTS STAY, AS 01-03 (3 CHANGE NUMBER)")
                           && asked.size() == 2 && asked[0].startsWith ("DELETE THESE 3") && asked[1].startsWith ("CANCEL") && song.instruments[0].name == "Old Break",
                       "the preview names the 3 instruments nothing plays, in hex, and what stays; nothing deleted yet (" + title + ")" + sk);
                if (answer) answer (1); pump (2);
                check (shape (song) == before && song.instruments[6].name == "Pad" && said.contains ("CANCELLED"), "CANCEL: nothing changed" + sk);
                ed.instruments.purgeUnusedInstruments(); if (answer) answer (0); pump (2); ed.refreshAll(); pump (2);
                const auto& b0 = song.blocks[0];
                const bool moved = song.instruments[0].name == "Kick" && song.instruments[1].name == "Lead" && song.instruments[2].name == "Tab" && song.instruments[3].name.empty() && song.instruments[6].name.empty()
                                && b0.at (0, 0).instr == 1 && b0.at (4, 1).instr == 2 && b0.at (4, 1).param == 3 && b0.at (8, 0).param == 6 && b0.lanes.size() == 1 && b0.lanes[0].target == prv::kAutoInstrumentBase + 1
                                && song.instruments[1].pluginState == std::vector<uint8_t> ({ 9, 8, 7 });
                check (moved && shape (song) == before && prv::checkInstrumentReferences (song).empty() && st.instrument == 1,
                       "DELETE: Kick, Lead, Tab are 01-03; the notes, the $ command, the automation lane and the plug-in settings followed; a volume of 06 is still 06; the selected instrument followed (" + shape (song) + ")" + sk);
                check (said.contains ("3 UNUSED INSTRUMENTS DELETED") && said.contains ("3 LEFT, 01-03"), "it says what it did (" + said + ")" + sk);
                {
                    const auto mb = prv::writeSong (song); auto backHeld = std::make_unique<prv::Song>(); auto& back = *backHeld; juce::String err;
                    const bool read = prv::readSong (mb.getData(), mb.getSize(), back, err);
                    // (a song file keeps plug-in settings only for an instrument that IS a plug-in; this rig has none to load, so the three marker bytes are compared in memory above, not here)
                    check (read && shape (back) == before.upToFirstOccurrenceOf (" state@", false, false) && back.instruments[2].name == "Tab" && prv::checkInstrumentReferences (back).empty(), "saved and read back: the same notes, $ command and lane (" + err + ")" + sk);
                }
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                const bool undone = song.instruments[0].name == "Old Break" && song.instruments[3].name == "Lead" && song.instruments[6].name == "Pad" && song.blocks[0].at (4, 1).instr == 4 && song.blocks[0].at (4, 1).param == 6
                                 && song.blocks[0].lanes[0].target == prv::kAutoInstrumentBase + 3 && song.instruments[3].pluginState.size() == 3 && shape (song) == before && st.instrument == 3;
                check (undone, "one undo: all six instruments back at their numbers, with every reference and the selection" + sk);
                r.proc->history.redo(); ed.refreshAll(); pump (2);
                check (song.instruments[1].name == "Lead" && song.blocks[0].at (4, 1).instr == 2 && shape (song) == before && prv::checkInstrumentReferences (song).empty(), "redo: purged again" + sk);
                title.clear(); said.clear(); ed.instruments.purgeUnusedInstruments(); pump (2);
                check (title.isEmpty() && said.startsWith ("NO UNUSED INSTRUMENTS"), "nothing unused: it says so (" + said + ")" + sk);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                r.proc->withLock ([&] { r.proc->player.playSong (0, 0); }); r.play (2);
                title.clear(); ed.instruments.purgeUnusedInstruments();
                const bool refused = title.isEmpty() && said.contains ("STOP PLAYBACK FIRST") && ed.instruments.applyInstrumentPurgeNow() == 0 && song.instruments[6].name == "Pad";
                r.proc->player.stop();
                check (refused, "while the song plays: refused (stop first), nothing changed" + sk);
                ed.instruments.status = wasStatus;
                prv::ui::menuHook() = saved;
            }
            // ---- Beta 3.1 Phase C: song notes (PF-021), feedback notes (PF-022), the autosave switch (PF-019)
            {
                auto& np = ed.getNotes();
                const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ui2_feedback_" + juce::String (skin));
                tmp.deleteRecursively(); tmp.createDirectory();
                prv::ui::NotesPanel::feedbackFileOverride() = tmp.getChildFile ("Feedback Notes.txt");
                // (NEW-062 Option B: the purge check above left a lane in this new song - corrected timing, so v43 with ATIM; the notes'
                // own version is checked without it)
                r.proc->withLock ([&] { song.notes.clear(); for (auto& b : song.blocks) b.lanes.clear(); });
                const int undo0 = r.proc->history.undoCount();
                ed.openNotes (false); pump (3);
                check (np.isOpen() && ! np.showingFeedback() && np.box.getText().isEmpty() && np.getBounds().getWidth() > 300 && np.box.getFont().getHeight() >= 15.0f,
                       "SONG NOTES: opens over the page, empty for a song with none, in large text (" + juce::String (np.box.getFont().getHeight(), 1) + " px)" + sk);
                np.box.insertTextAtCaret ("drop at bar 33\n"); pump (3);
                np.box.insertTextAtCaret ("fix the hats"); pump (3);
                check (song.notes == "drop at bar 33\nfix the hats" && r.proc->history.undoCount() == undo0 + 1, "typed: the notes are in the song, as one undo step" + sk);
                {
                    const auto mb = prv::writeSong (song); auto backHeld = std::make_unique<prv::Song>(); auto& back = *backHeld; juce::String err;
                    check (prv::songFileVersion (mb.getData(), mb.getSize()) == 39 && prv::readSong (mb.getData(), mb.getSize(), back, err) && back.notes == song.notes,
                           "saved and read back: the notes are there (file version 39)" + sk);
                }
                // the feedback notes: another place altogether
                np.feedbackTab.onClick(); pump (3);
                check (np.showingFeedback() && np.box.getText().isEmpty() && np.bugBtn.isVisible() && np.exportBtn.isVisible(), "FEEDBACK tab: its own notepad, empty at first" + sk);
                np.addFeedbackEntry ("BUG"); np.box.insertTextAtCaret ("Delete in the block list removed a note"); pump (3);
                const auto fb = prv::ui::NotesPanel::feedbackFile().loadFileAsString();
                check (fb.contains ("=== SESSION ") && fb.contains ("BUG 001") && fb.contains ("Twisted Tracker") && fb.contains ("Delete in the block list removed a note") && song.notes == "drop at bar 33\nfix the hats",
                       "+ BUG, typed: a numbered entry under a dated session line in the feedback file (item 45); the song's notes untouched" + sk);
                const auto exported = np.exportFeedback (tmp);
                check (exported.existsAsFile() && exported.loadFileAsString() == fb && exported.getFileName().startsWith ("Twisted Tracker feedback"), "EXPORT: a copy to send (" + exported.getFileName() + ")" + sk);
                np.copyBtn.onClick(); pump (1);
                // another song: the song notes go with the song, the feedback stays
                np.close(); pump (2);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (song.notes.empty(), "undo: the song has no notes again" + sk);
                { const auto mb = prv::writeSong (song); check (prv::songFileVersion (mb.getData(), mb.getSize()) < 39, "... and is saved in the older format again" + sk); }
                ed.openNotes (true); pump (3);
                check (np.isOpen() && np.showingFeedback() && np.box.getText() == fb.removeCharacters ("\r"), "FEEDBACK NOTES opened again (as after any song): what was written is there (" + juce::String (np.box.getText().length()) + " / " + juce::String (fb.length()) + " fb=" + juce::String ((int) np.showingFeedback()) + ")" + sk);
                np.keyPressed (K (K::escapeKey)); pump (2);
                check (! np.isOpen(), "Esc closes it" + sk);
                prv::ui::NotesPanel::feedbackFileOverride() = juce::File();
                tmp.deleteRecursively();
                // the autosave switch
                const bool was = ed.autosaveOn();
                ed.setAutosaveOn (false); pump (2);
                const bool off = ! ed.autosaveOn() && ! prv::prefs().getBoolValue ("autosaveOn", true);
                ed.setAutosaveOn (true); pump (2);
                check (off && ed.autosaveOn() && prv::prefs().getBoolValue ("autosaveOn", false), "AUTOSAVE off, then on: the switch is kept with the app's settings" + sk);
                ed.setAutosaveOn (was);
            }
            // PF-010: the name shown
            check (ed.blockPanel.isVisible(), "(window up)" + sk);
        }
    }

    // POLAR Design A, revision 2 (approved 9 Dec 2026): the layout's rules, and that every control still does what it did
    static void polarRevision2()
    {
        line ("== POLAR Design A revision 2: one transport row with the banks in it, MASTER dial, AUDIO list, one bottom row, the grouped menu");
        using V = PaulaProcessor::EditorState::View;
        auto oneRow = [] (std::initializer_list<juce::Component*> cs)
        {
            int y = -1; bool ok = true;
            for (auto* c : cs) { if (! c->isVisible()) { ok = false; continue; } if (y < 0) y = c->getBounds().getCentreY(); ok = ok && std::abs (c->getBounds().getCentreY() - y) <= 2; }
            return ok;
        };
        auto noOverlap = [] (std::vector<juce::Component*> cs, int windowW)
        {
            std::sort (cs.begin(), cs.end(), [] (auto* a, auto* b) { return a->getX() < b->getX(); });
            bool ok = true;
            for (size_t i = 0; i < cs.size(); ++i)
            {
                ok = ok && cs[i]->getX() >= 0 && cs[i]->getRight() <= windowW && cs[i]->getWidth() > 8;
                if (i + 1 < cs.size()) ok = ok && cs[i]->getRight() <= cs[i + 1]->getX() + 1;
            }
            return ok;
        };
        {
            Rig r (22);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& pat = ed.pattern;
            auto show = [&] (int tracks, bool big, int track) { r.proc->withLock ([&] { song.numTracks = tracks; }); st.fourTrackView = big; st.track = track; st.view = V::Pattern; ed.refreshAll(); ed.resized(); pump (5); };
            check (ed.isPolarR2(), "POLAR uses revision 2");
            // ---- the height recovered: the same window with the checkpoint 3 layout
            show (16, false, 9);
            const int hAfter16 = pat.getHeight(), yAfter16 = pat.getY();
            show (8, false, 1);
            const int hAfter8 = pat.getHeight();
            check (hAfter8 == hAfter16 && pat.getY() == yAfter16, "the pattern is the same height and in the same place with 8 or 16 tracks: the banks take no row (" + juce::String (hAfter8) + " / " + juce::String (hAfter16) + " px)");
            PaulaEditor::polarR2Enabled = false; ed.resized(); pump (5);
            const int hBefore8 = pat.getHeight();
            show (16, false, 9);
            const int hBefore16 = pat.getHeight();
            check (! ed.isPolarR2() && ed.tempoBox.steppersShown() && ed.a500Btn.isVisible() && ed.zoomIn.isVisible() && ! ed.masterDial.isVisible() && ! ed.audioBtn.isVisible(),
                   "(the checkpoint 3 layout comes back whole when revision 2 is off: - / + keys, model keys, A- / A+)");
            PaulaEditor::polarR2Enabled = true; ed.resized(); pump (5);
            check (ed.isPolarR2() && hAfter8 - hBefore8 >= 95 && hAfter16 - hBefore16 >= 125,
                   "pattern height at 1440 x 940: 8 tracks " + juce::String (hBefore8) + " -> " + juce::String (hAfter8) + " px (+" + juce::String (hAfter8 - hBefore8) + "), 16 tracks "
                   + juce::String (hBefore16) + " -> " + juce::String (hAfter16) + " px (+" + juce::String (hAfter16 - hBefore16) + ")");
            // ---- the transport row
            show (16, false, 9);
            check (ed.bankBar.isVisible() && ed.bankBar.banks() == 4 && oneRow ({ &ed.playSongBtn, &ed.playBlockBtn, &ed.stopBtn, &ed.editBtn, &ed.loopBtn, &ed.tempoBox, &ed.speedBox, &ed.octBox, &ed.stepBox, &ed.mixerBtn, &ed.bankBar, &ed.trkBox })
                   && ed.bankBar.getX() >= ed.mixerBtn.getRight() && ed.bankBar.getRight() <= ed.trkBox.getX(),
                   "16 tracks, normal view: two banks (1-8, 9-16) and (the owner's, 14 Dec 2026) 16 CH and FULL in the transport row, between MIXER and TRK");
            check (noOverlap ({ &ed.playSongBtn, &ed.playBlockBtn, &ed.stopBtn, &ed.editBtn, &ed.loopBtn, &ed.tempoBox, &ed.speedBox, &ed.octBox, &ed.stepBox, &ed.mixerBtn, &ed.bankBar, &ed.trkBox }, ed.getWidth()),
                   "... nothing in the row overlaps or leaves the window");
            ed.bankBar.mouseDown (mouseAt (ed.bankBar, ed.bankBar.bankRect (0).getCentre())); pump (3);
            check (pat.firstTrack() == 0 && st.track == 1, "a click on 1-8 shows tracks 1-8, the cursor on the same place there");
            ed.bankBar.mouseDown (mouseAt (ed.bankBar, ed.bankBar.bankRect (1).getCentre())); pump (3);
            check (pat.firstTrack() == 8 && st.track == 9, "a click on 9-16 shows tracks 9-16");
            show (16, true, 13);
            check (ed.bankBar.isVisible() && ed.bankBar.banks() == 4 && pat.firstTrack() == 12, "BIG VIEW: four banks (1-4, 5-8, 9-12, 13-16), the cursor's shown");
            ed.bankBar.mouseDown (mouseAt (ed.bankBar, ed.bankBar.bankRect (1).getCentre())); pump (3);
            check (pat.firstTrack() == 4, "BIG VIEW: a click on 5-8 shows tracks 5-8");
            show (12, true, 1);
            check (ed.bankBar.banks() == 3, "12 tracks, BIG VIEW: three banks - a range the song doesn't have isn't shown");
            show (8, false, 1);
            check (! ed.bankBar.isVisible(), "8 tracks, normal view: no banks (every track is on the page)");
            show (8, true, 1);
            check (ed.bankBar.isVisible() && ed.bankBar.banks() == 2, "8 tracks, BIG VIEW: 1-4 and 5-8");
            show (16, false, 9);
            // ---- the value fields: no - / +; drag, wheel, the same ranges
            check (! ed.tempoBox.steppersShown() && ! ed.speedBox.steppersShown() && ! ed.octBox.steppersShown() && ! ed.stepBox.steppersShown() && ! ed.trkBox.steppersShown(),
                   "BPM, SPD, OCT, STEP and TRK have no - / + keys");
            {
                auto& b = ed.tempoBox;
                b.setValue (120, true);
                const juce::Point<float> at ((float) b.getWidth() - 12.0f, (float) b.getHeight() * 0.5f);
                b.mouseDown (mouseAt (b, at));
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                b.mouseDrag (juce::MouseEvent (src, at.translated (0, -80.0f), juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &b, &b, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, true));
                check (song.tempo > 120, "BPM: dragging its number up raises the tempo (120 -> " + juce::String (song.tempo) + ")");
                juce::MouseWheelDetails w; w.deltaX = 0; w.deltaY = 0.5f; w.isReversed = false; w.isSmooth = false; w.isInertial = false;
                const int was = song.tempo;
                b.mouseWheelMove (mouseAt (b, at), w);
                check (song.tempo > was, "BPM: the wheel over it raises the tempo");
                b.setValue (999, true); const int top = song.tempo; b.setValue (1, true);
                check (top == 255 && song.tempo == 32, "BPM keeps its range (32 to 255)");
                b.setValue (174, true);
                ed.tickModern();   // (TRK's range follows the song's tracks on the window's tick)
                ed.trkBox.setValue (12, true);
                check (st.track == 11, "TRK still moves the cursor to a track (12)");
            }
            // ---- MONITOR (PW.4 C04: the old MASTER dial): the listening level, 0 to 100 %, the processor's - the player (the mix) untouched
            {
                check (ed.masterDial.isVisible() && ! ed.volSlider.isVisible() && ! ed.sepSlider.isVisible() && ed.outMeter.isVisible() && ed.outMeter.stacked
                       && ed.outMeter.getBounds().getCentreY() < ed.playSongBtn.getY() && ed.masterDial.getRight() <= ed.outMeter.getX(),
                       "MONITOR dial and the L / R meters are in the command row; the VOL and SEP sliders are not shown");
                ed.setMasterPercent (40);
                check (std::abs (r.proc->monitor() - 0.4f) < 0.001f && ed.masterPercent() == 40 && std::abs (r.proc->player.options.studyGain - 1.0f) < 1e-9f,
                       "MONITOR 40% sets the processor's listening level to 0.40; the player's output level stays 1");
                ed.setMasterPercent (500); const float top = r.proc->monitor(); ed.setMasterPercent (-5);
                check (std::abs (top - 1.0f) < 0.001f && r.proc->monitor() < 0.001f, "MONITOR keeps its range (0 to 100%: no gain above unity)");
                ed.setMasterPercent (50);
                auto& d = ed.masterDial;
                const juce::Point<float> at (10.0f, 10.0f);
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                d.mouseDown (mouseAt (d, at));
                d.mouseDrag (juce::MouseEvent (src, at.translated (0, -40.0f), juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, &d, &d, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, true));
                const int coarse = ed.masterPercent();
                ed.setMasterPercent (50);
                d.mouseDown (mouseAt (d, at));
                d.mouseDrag (juce::MouseEvent (src, at.translated (0, -40.0f), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier), 1.0f, 0, 0, 0, 0, &d, &d, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, true));
                check (coarse == 70 && ed.masterPercent() == 55, "the dial: 40 pixels up = +20%; with Shift +5% (fine) (" + juce::String (coarse) + ", " + juce::String (ed.masterPercent()) + ")");
                ed.setMasterPercent (100);
            }
            // ---- AUDIO: the six models, each through its own key
            {
                check (ed.audioBtn.isVisible() && ! ed.a500Btn.isVisible() && ! ed.s1000Btn.isVisible() && ! ed.steppedBtn.isVisible() && ! ed.ledBtn.isVisible(),
                       "AUDIO is shown; the six model keys and (PG-020) the four option keys are not");
                bool all = true; juce::String names;
                const std::pair<prv::ui::PixButton*, prv::PaulaOptions::Model> ms[] = { { &ed.a1200Btn, prv::PaulaOptions::Model::A1200 }, { &ed.a4000Btn, prv::PaulaOptions::Model::A4000 }, { &ed.cleanBtn, prv::PaulaOptions::Model::Clean },
                                                                                       { &ed.s950Btn, prv::PaulaOptions::Model::S950 }, { &ed.s1000Btn, prv::PaulaOptions::Model::S1000 }, { &ed.a500Btn, prv::PaulaOptions::Model::A500 } };
                for (auto& [key, model] : ms)
                {
                    key->onClick(); ed.tickModern(); pump (2);
                    all = all && r.proc->player.options.model == model && ed.audioBtn.getButtonText().endsWith (key->getButtonText());
                    names << ed.audioBtn.getButtonText().fromLastOccurrenceOf (" ", false, false) << " ";
                }
                check (all, "each model's own key still sets the model, and AUDIO shows it (" + names.trim() + ")");
                ed.setSeparation (0.5f);
                check (std::abs (r.proc->player.options.stereoSep - 0.5f) < 0.001f, "stereo separation (now in the menu) still sets the player's separation");
                ed.setSeparation (0.2f);
            }
            // ---- the bottom row
            {
                // (item 44, CP5: FOLLOW moved to the transport row beside LOOP - checked there below and in the PW section)
                std::vector<juce::Component*> row { &ed.audioBtn, &ed.viewBtn, &ed.panelsBtn, &ed.skinBtn, &ed.specBtn, &ed.fx2Btn, &ed.autoBtn, &ed.recAutoBtn, &ed.radioBtn, &ed.viewMoreBtn };
                bool same = true; for (auto* c : row) same = same && c->isVisible() && std::abs (c->getBounds().getCentreY() - row[0]->getBounds().getCentreY()) <= 2;
                check (same && noOverlap (row, ed.getWidth()) && row[0]->getBottom() <= ed.getHeight(), "AUDIO, the view keys, RADIO (PG-016) and MORE are in one bottom row at 1440 x 940, none overlapping (PG-020: the four options in AUDIO)");
                bool inMore = true; for (auto* b : { &ed.grooveBtn, &ed.liveBtn }) inMore = inMore && ! b->isVisible() && std::find (ed.viewOverflow.begin(), ed.viewOverflow.end(), b) != ed.viewOverflow.end();
                check (inMore && std::find (ed.viewOverflow.begin(), ed.viewOverflow.end(), &ed.radioBtn) == ed.viewOverflow.end(), "GROOVE and LIVE are in MORE (not removed); RADIO is not (PG-016)");
                {
                    // (PG-016) RADIO is the same key it was, with its own callback (pressed on the radio page it goes back;
                    // opening the page is not done here: it would start the station directory's network fetch)
                    const auto was = st.view;
                    st.view = V::Radio;
                    ed.radioBtn.onClick(); ed.tickModern(); pump (2);
                    check (st.view != V::Radio && ed.radioBtn.isVisible() && ed.radioBtn.onClick != nullptr && ed.radioBtn.getWidth() > ed.radioBtn.getHeight(),
                           "RADIO (bottom row): its own callback (on the radio page it goes back); a rectangular key (" + ed.radioBtn.getBounds().toString() + ")");
                    st.view = was; ed.refreshAll(); ed.resized(); pump (2);
                }
                check (ed.statusLabel.isVisible() && ed.statusLabel.getBottom() <= ed.newBtn.getY() && ed.statusLabel.getWidth() > 200, "the status read-out is in the title row (" + juce::String (ed.statusLabel.getWidth()) + " px wide, two lines)");
                ed.setStatus ("A TEST MESSAGE"); pump (2);
                check (ed.statusLabel.getText() == "A TEST MESSAGE", "... and shows what the app says");
            }
            // ---- the grouped menu
            {
                const auto menu = ed.buildAppMenu();
                juce::StringArray heads, names; bool mp3Off = false, recentSub = false; int enabled = 0;
                for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                {
                    const auto& i = it.getItem();
                    if (i.isSectionHeader) heads.add (i.text); else if (! i.isSeparator) { names.add (i.text); if (i.isEnabled) ++enabled; }
                    if (i.text.startsWith ("Export MP3")) mp3Off = ! i.isEnabled;
                    if (i.text == "Recent Projects") recentSub = i.subMenu != nullptr;
                }
                check (heads == juce::StringArray { "PROJECT", "IMPORT & EXPORT", "EDITING & RECORDING", "DISPLAY & APPEARANCE", "AUDIO & MIDI", "HELP & SUPPORT" }, "the menu's six groups, in the approved order");
                bool has = true;
                for (auto* n : { "New Project", "Save As...", "Song Notes", "Autosave", "Save MOD...", "Render WAV...", "Export Stems...", "Export Samples...", "Open Shared Project...", "Full Velocity", "Note-offs", "Capture",
                                 "Sample Recording...", "Purge Unused Blocks...", "Purge Unused Instruments...", "Grid Settings...", "CRT Effect", "Follow External Clock", "Shared Folder...", "Feedback Notes",
                                 "FX Command Reference...", "Diagnostics...", "Open Log Folder", "About Twisted Tracker", "All Commands..." })
                    if (! names.contains (n)) { has = false; line (juce::String ("        missing: ") + n); }
                check (has && mp3Off && recentSub, "every approved entry is there; Export MP3 is shown as not available; Recent Projects is a list");
                // entries do what the keys do
                const bool wasNotes = ed.getNotes().isOpen();
                for (juce::PopupMenu::MenuItemIterator it (menu); it.next();) if (it.getItem().text == "Song Notes" && it.getItem().action) it.getItem().action();
                pump (5);
                check (! wasNotes && ed.getNotes().isOpen(), "Song Notes in the menu opens the song's notes");
                ed.getNotes().close(); pump (3);
                const bool crtWas = ed.crtOn();
                for (juce::PopupMenu::MenuItemIterator it (menu); it.next();) if (it.getItem().text == "CRT Effect" && it.getItem().action) it.getItem().action();
                check (ed.crtOn() != crtWas, "CRT Effect in the menu switches it");
                ed.setCrt (crtWas);
                // Recent Projects: a saved song is first in the list, and opens
                const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ui2 recent test.prv"); f.deleteFile();
                ed.writeSongTo (f, false); ed.waitForSave(); pump (20);
                const auto rec = PaulaEditor::recentSongs();
                check (f.existsAsFile() && rec.size() > 0 && rec[0] == f.getFullPathName(), "a saved song is first in Recent Projects");
                r.proc->withLock ([&] { song.tempo = 99; });
                bool opened = false;
                { const auto m2 = ed.buildAppMenu(); for (juce::PopupMenu::MenuItemIterator it (m2); it.next();) if (it.getItem().text == "Recent Projects") for (juce::PopupMenu::MenuItemIterator j (*it.getItem().subMenu); j.next();) if (j.getItem().text.startsWith (f.getFileName()) && j.getItem().action) { j.getItem().action(); opened = true; } }
                pump (5);
                check (opened && song.tempo == 174, "choosing it there opens it (the tempo is the saved one again)");
                f.deleteFile();
                check (! PaulaEditor::recentSongs().contains (f.getFullPathName()), "a file that no longer exists is not offered");
            }
            // ---- the views it has to keep working with
            for (int d : { 0, 1, 2, 4, 8 })
            {
                st.blockView = d; show (16, false, 9);
                check (pat.isVisible() && pat.getHeight() > 300 && pat.getBottom() <= ed.audioBtn.getY(), juce::String ("view ") + (d == 0 ? "SCROLL" : d == 1 ? "FULL" : d == 2 ? "1/2" : d == 4 ? "1/4" : "1/8") + ": the pattern is above the bottom row (" + juce::String (pat.getHeight()) + " px)");
            }
            st.blockView = 0;
            ed.setLane (true); show (16, false, 9);
            check (ed.getLane().isVisible() && ed.getLane().getBottom() <= pat.getY() && ed.bankBar.getBounds().getCentreY() < ed.getLane().getY(), "ARRANGER open: above the pattern; the banks stay in the transport row");
            ed.setLane (false);
            st.showSpectrum = false; show (16, false, 9); const int noSpec = pat.getHeight();
            st.showSpectrum = true; show (16, false, 9);
            check (noSpec > pat.getHeight() && ed.spectrum.isVisible(), "SPECTRUM off gives its room to the pattern, on brings it back");
        }
        // ---- narrow and wide windows: still one transport row, one bottom row
        for (auto [w, h] : { std::pair<int, int> { 1180, 760 }, { 1280, 800 }, { 1100, 940 }, { 1920, 1200 }, { 2560, 1440 } })
        {
            Rig r (22, w, h);
            auto& ed = *r.ed; auto& st = r.proc->editorState;
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; }); st.fourTrackView = true; st.track = 13; ed.refreshAll(); ed.resized(); pump (5);
            std::vector<juce::Component*> tr { &ed.playSongBtn, &ed.playBlockBtn, &ed.stopBtn, &ed.editBtn, &ed.loopBtn, &ed.followBtn, &ed.homeBtn, &ed.tempoBox, &ed.speedBox, &ed.octBox, &ed.stepBox, &ed.mixerBtn, &ed.bankBar, &ed.trkBox };
            bool same = true; for (auto* c : tr) same = same && c->isVisible() && std::abs (c->getBounds().getCentreY() - tr[0]->getBounds().getCentreY()) <= 2;
            const float minBank = ed.bankBar.bankRect (0).getWidth() / prv::ui::modern::live().scale;
            check (same && noOverlap (tr, ed.getWidth()) && ed.bankBar.banks() == 4 && minBank >= 44.0f,
                   juce::String (ed.getWidth()) + " x " + juce::String (ed.getHeight()) + " (asked for " + juce::String (w) + " x " + juce::String (h) + "), BIG VIEW, 16 tracks: one transport row with four banks, FOLLOW and HOME (items 44 / 53), nothing overlapping (a bank is " + juce::String (minBank, 0) + " wide at the layout's scale)");
            std::vector<juce::Component*> bottom; for (auto* b : { &ed.viewBtn, &ed.panelsBtn, &ed.skinBtn, &ed.specBtn, &ed.fx2Btn, &ed.autoBtn, &ed.recAutoBtn }) if (b->isVisible()) bottom.push_back (b);
            bottom.push_back (&ed.audioBtn); bottom.push_back (&ed.radioBtn); bottom.push_back (&ed.viewMoreBtn);   // (PG-016: RADIO is always in the row)
            bool sameB = true; for (auto* c : bottom) sameB = sameB && c->isVisible() && std::abs (c->getBounds().getCentreY() - ed.audioBtn.getBounds().getCentreY()) <= 2;
            if (! (sameB && noOverlap (bottom, ed.getWidth()))) for (auto* c : bottom) line ("        " + c->getBounds().toString());
            const bool radioOut = std::find (ed.viewOverflow.begin(), ed.viewOverflow.end(), &ed.radioBtn) == ed.viewOverflow.end();
            check (sameB && noOverlap (bottom, ed.getWidth()) && ed.audioBtn.isVisible() && ed.viewMoreBtn.isVisible() && radioOut && (int) bottom.size() + (int) ed.viewOverflow.size() - 2 == 10,
                   "... one bottom row; " + juce::String ((int) bottom.size()) + " of the ten keys shown (RADIO among them), the rest in MORE (FOLLOW: transport row, item 44)");
        }
        // ---- the other skins are as they were
        for (int skin : { 21, 0 })
        {
            Rig r (skin);
            auto& ed = *r.ed;
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; }); r.proc->editorState.track = 9; ed.refreshAll(); ed.resized(); pump (5);
            // (PG-020) MUTATOR: the models and options are AUDIO's list there too; the retro skins keep the keys
            const bool audioOk = skin == 21 ? (ed.audioBtn.isVisible() && ! ed.a500Btn.isVisible()) : (ed.a500Btn.isVisible() && ! ed.audioBtn.isVisible());
            check (! ed.isPolarR2() && ed.tempoBox.steppersShown() && audioOk && ! ed.masterDial.isVisible() && ed.bankBar.isVisible() && ed.bankBar.getY() > ed.mixerBtn.getBottom(),
                   juce::String (skin == 21 ? "MUTATOR" : "WORKBENCH") + " is not changed by revision 2: - / + keys, " + (skin == 21 ? "AUDIO (PG-020)" : "model keys") + ", the banks bar in its own row");
            ed.setSkin (22); ed.resized(); pump (5);
            const bool on = ed.isPolarR2() && ! ed.tempoBox.steppersShown();
            ed.setSkin (skin); ed.resized(); pump (5);
            const bool audioBack = skin == 21 ? (ed.audioBtn.isVisible() && ! ed.a500Btn.isVisible()) : (ed.a500Btn.isVisible() && ! ed.audioBtn.isVisible());
            check (on && ! ed.isPolarR2() && ed.tempoBox.steppersShown() && audioBack && ed.zoomIn.isVisible() && ! ed.masterDial.isVisible(), "... and comes back whole after a visit to POLAR");
        }
    }

    // ---- Beta 3.1 checkpoint 9: PG-021, an instrument's EQ and FX pages beside the panels under POLAR, as EDIT and PARAMS are
    static void integratedEqFx()
    {
        line ("U. EQ AND FX IN THE WINDOW (PG-021): under POLAR an instrument's EQ / FX page and its inserts' pages sit beside the panels like EDIT and PARAMS; the other skins unchanged");
        using V = PaulaProcessor::EditorState::View;
        auto keyShown = [] (juce::Component& page, const juce::String& text)
        {
            for (auto* c : page.getChildren())
                if (auto* b = dynamic_cast<juce::Button*> (c)) if (b->isVisible() && b->getButtonText() == text) return true;
            return false;
        };
        auto clean = [] (juce::Component& page, juce::String& what)
        {
            std::vector<juce::Component*> kids;
            for (auto* c : page.getChildren()) if (c->isVisible() && ! c->getBounds().isEmpty()) kids.push_back (c);
            int bad = 0;
            for (size_t i = 0; i < kids.size(); ++i)
            {
                const auto b = kids[i]->getBounds();
                if (! page.getLocalBounds().contains (b)) { ++bad; what << " out:" << b.toString(); }
                for (size_t j = i + 1; j < kids.size(); ++j)
                    if (b.intersects (kids[j]->getBounds())) { ++bad; what << " [" << b.toString() << " x " << kids[j]->getBounds().toString() << "]"; }
            }
            return bad == 0;
        };
        auto setUp = [] (Rig& r)   // (effects in instrument 1's first two inserts and instrument 4's first; a point on instrument 1's EQ)
        {
            r.proc->withLock ([&]
            {
                auto& m = r.proc->song.mixer;
                prv::initFxSlot (m.slot (prv::instrumentSlot (0, 0)), prv::FxType::Delay);
                prv::initFxSlot (m.slot (prv::instrumentSlot (0, 1)), prv::FxType::Reverb);
                prv::initFxSlot (m.slot (prv::instrumentSlot (3, 0)), prv::FxType::Chorus);
                auto& b = r.proc->song.instruments[0].eq.band[0];
                b.used = b.on = true; b.type = prv::EqType::Bell; b.freq = 2400.0f; b.gain = 4.5f; b.q = 1.2f;
            });
            r.proc->updateMixerEffects();
        };
        auto render = [] (Rig& r)   // (the song from the start, 300 blocks of 480)
        {
            r.proc->withLock ([&] { r.proc->player.stop(); r.proc->player.playSong (0); });
            std::vector<float> out; juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
            for (int i = 0; i < 300; ++i) { b.clear(); r.proc->processBlock (b, m); for (int c = 0; c < 2; ++c) out.insert (out.end(), b.getReadPointer (c), b.getReadPointer (c) + 480); }
            r.proc->withLock ([&] { r.proc->player.stop(); });
            return out;
        };
        // ---- POLAR (and POLAR HERITAGE, which has POLAR's window): every size, and A+
        for (int skin : { 22, 24 })
        {
            const juce::String sk = skin == 22 ? "POLAR " : "POLAR HERITAGE ";
            Rig r (skin); setUp (r);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& mx = ed.getMixer(); auto& ip = ed.getInstruments();
            const int dims[][3] = { { 1280, 800, 0 }, { 1440, 940, 0 }, { 1920, 1080, 0 }, { 2560, 1440, 0 }, { 3840, 2160, 0 }, { 1920, 1080, 1 }, { 1280, 800, 1 } };
            for (auto& d : dims)
            {
                if (skin == 24 && d[0] != 1440) continue;
                ed.setSize (d[0], d[1]); pump (5);
                if (d[2] == 1 && st.uiZoom == 0) { ed.zoomIn.triggerClick(); pump (5); }
                const juce::String sz = sk + juce::String (d[0]) + " x " + juce::String (d[1]) + (d[2] ? " A+" : "") + ": ";
                st.instrument = 0; ed.refreshAll();
                ip.openParams(); ed.resized(); pump (5);   // (PARAMS laid out afresh: its page area)
                const auto paramsArea = ed.params.getBounds();
                // PARAMS' place: the same left, top and width; down to the spectrum strip's bottom too (EQ / FX have their own analysers)
                auto inPlace = [&] { const auto b = mx.getBounds(); return b.getX() == paramsArea.getX() && b.getY() == paramsArea.getY() && b.getWidth() == paramsArea.getWidth()
                                                                           && b.getBottom() >= paramsArea.getBottom() && b.getBottom() <= ed.getHeight(); };
                // (M-5, owner 24 Dec 2026: the V4 interface is POLAR's default) the panel's EQ/FX key opens the instrument's EQ page - in PARAMS'
                // place beside the panels, as before (the approved plan's dock is on EDIT and FX); its inserts' pages are focused: from PARAMS'
                // top across the window, above the fixed dock with the instrument's bank, the SEQUENCE, BLOCK and INSTRUMENTS panels hidden
                auto focusedPlace = [&] { const auto b = mx.getBounds(); auto& dk = ed.bankDock;
                                          return b.getY() == paramsArea.getY() && b.getX() <= paramsArea.getX() && b.getRight() >= paramsArea.getRight() && b.getX() >= 0 && b.getRight() <= ed.getWidth()
                                                 && dk.isVisible() && dk.bank() == st.instrument && b.getBottom() <= dk.getY() && dk.getBottom() <= ed.getHeight(); };
                auto panelsAway = [&] { return ! ed.sequence.isVisible() && ! ed.blockPanel.isVisible() && ! ed.instruments.isVisible(); };
                ip.openEqFx(); pump (5);
                juce::String what;
                const bool beside = st.view == V::Mixer && mx.insetInWindow() && inPlace() && ! ed.bankDock.isVisible()
                                 && ed.sequence.isVisible() && ed.blockPanel.isVisible() && ed.instruments.isVisible();
                const bool keys = ! keyShown (mx, "CLOSE") && ! keyShown (mx, "BACK") && ! ed.mixerBtn.getToggleState() && ! ed.spectrum.isVisible();
                if (! (beside && keys))
                    what << " (view " << (int) st.view << " inset " << (int) mx.insetInWindow() << " params " << paramsArea.toString() << " panels " << (int) ed.sequence.isVisible()
                         << (int) ed.blockPanel.isVisible() << (int) ed.instruments.isVisible() << " CLOSE " << (int) keyShown (mx, "CLOSE") << " BACK " << (int) keyShown (mx, "BACK")
                         << " MIXER " << (int) ed.mixerBtn.getToggleState() << " spectrum " << (int) ed.spectrum.isVisible() << ")";
                check (beside && keys && clean (mx, what), sz + "EQ/FX (the instrument's EQ page) in PARAMS' place " + mx.getBounds().toString() + " (PARAMS " + paramsArea.toString() + ")"
                       + " beside the SEQUENCE, BLOCK and INSTRUMENTS panels, no dock; no CLOSE / BACK; MIXER not lit; nothing overlapping or outside" + what);
                mx.openEffect (prv::instrumentSlot (0, 0)); pump (5);   // (as a click on its insert 1)
                what.clear();
                const bool fx = mx.insetInWindow() && focusedPlace() && panelsAway()
                             && ! keyShown (mx, "CLOSE") && ! keyShown (mx, "BACK") && keyShown (mx, "<") && keyShown (mx, ">");
                if (! fx) what << " (page " << mx.getBounds().toString() << ", the dock " << ed.bankDock.getBounds().toString() << (ed.bankDock.isVisible() ? "" : " hidden") << ", panels "
                               << (int) ed.sequence.isVisible() << (int) ed.blockPanel.isVisible() << (int) ed.instruments.isVisible() << ")";
                check (fx && clean (mx, what), sz + "its insert 1's page (DELAY) focused - from PARAMS' top across the window above the dock (the instrument's bank), the panels hidden; < > kept; no CLOSE / BACK; nothing overlapping or outside" + what);
                if (d[2] == 1) { ed.zoomOut.triggerClick(); pump (5); }
            }
            if (skin == 24) continue;
            ed.setSize (1440, 940); pump (5);
            // ---- navigation: Tab, the instruments panel's keys, Esc, MIXER
            ip.openSampleEditor(); pump (5);
            ed.cycleInstrumentPages (1); pump (5);
            const bool tab1 = st.view == V::Mixer && mx.insetInWindow() && ed.instruments.isVisible() && ! ed.bankDock.isVisible();
            ed.cycleInstrumentPages (1); pump (5);
            const bool tab2 = st.view == V::Params && ed.instruments.isVisible() && ! ed.bankDock.isVisible();
            ed.cycleInstrumentPages (-1); pump (5);
            const bool tab3 = st.view == V::Mixer && mx.insetInWindow();
            check (tab1 && tab2 && tab3, "POLAR: Tab from EDIT gives EQ/FX beside the panels (the EQ page: no dock), then PARAMS; Shift+Tab back to EQ/FX");
            ip.openParams(); pump (5);
            const bool toParams = st.view == V::Params;
            ip.openEqFx(); pump (5);
            ip.openSampleEditor(); pump (5);
            check (toParams && st.view == V::SampleEdit && ed.instruments.isVisible(), "POLAR: from EQ/FX the panel's PARAMS and EDIT keys open their pages (the navigation that replaces CLOSE / BACK)");
            ip.openParams(); pump (5); ip.openEqFx(); pump (5);
            mx.openEffect (prv::instrumentSlot (0, 1)); pump (5);
            mx.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (5);
            const bool escFx = st.view == V::Mixer && mx.showsInstrument() && mx.insetInWindow();
            mx.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (5);
            check (escFx && st.view == V::Params, "POLAR: Esc on an insert's page goes back to the EQ / FX page; Esc there goes back to PARAMS, where it was opened");
            ip.openEqFx(); pump (5);
            ed.mixerBtn.onClick(); pump (5);
            const bool mixerFull = st.view == V::Mixer && mx.page() == prv::ui::MixerPage::Page::Strips && ! mx.insetInWindow()
                                && ! ed.instruments.isVisible() && keyShown (mx, "CLOSE") && ed.mixerBtn.getToggleState();
            check (mixerFull, "POLAR: MIXER on the EQ / FX page opens the MIXER itself (full width, the panels away, CLOSE, MIXER lit), as before");
            ed.mixerBtn.onClick(); pump (5);
            check (st.view == V::Pattern, "POLAR: MIXER again closes it (the pattern)");
            // ---- the selection: another instrument picked in the panel (now in view)
            ip.openEqFx(); pump (5);
            st.instrument = 3; ed.refreshAll(); pump (5);
            const bool followEq = mx.showsInstrument() && mx.channelInstrument() == 3;
            mx.openEffect (prv::instrumentSlot (3, 0)); pump (5);
            st.instrument = 0; ed.refreshAll(); pump (5);
            const bool followFx = mx.effectSlot() == prv::instrumentSlot (0, 0) && mx.insetInWindow();
            mx.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (5);
            check (followEq && followFx && mx.showsInstrument() && mx.channelInstrument() == 0,
                   "POLAR: picking another instrument in the panel takes the page to it (its EQ / FX, or the same insert); Esc then goes to that instrument's EQ / FX");
            // ---- live adjustment during playback; one undo step; redo
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            r.play (20);
            mx.eqGraph.selected = 0; mx.refresh(); pump (5);
            mx.ptGain.setValue (prv::ui::mixmap::gainToSlider (-3.0f), true);
            r.play (20);
            const auto& band = r.proc->song.instruments[0].eq.band[0];
            const bool live = r.proc->player.isPlaying() && std::abs (band.gain + 3.0f) < 0.1f;
            ed.undoBtn.onClick(); pump (5);
            const bool undone = std::abs (band.gain - 4.5f) < 0.01f && r.proc->player.isPlaying();
            ed.redoBtn.onClick(); pump (5);
            const bool redone = std::abs (band.gain + 3.0f) < 0.1f && r.proc->player.isPlaying() && st.view == V::Mixer && mx.insetInWindow();
            check (live && undone && redone, "POLAR: the EQ point's GAIN moved on the page while the song plays (playing on, the song changed at once); UNDO puts +4.5 dB back, REDO -3 dB, still playing, the page still beside the panels");
            // ---- automation from the page
            mx.openEffect (prv::instrumentSlot (0, 0)); pump (5);
            ed.lastTouched = { -1, -1 };
            mx.param[0]->onDragStart();
            const bool touched = ed.lastTouched == std::pair<int, int> { prv::instrumentSlot (0, 0), 0 };
            mx.onAutomate (prv::instrumentSlot (0, 0), 0); pump (5);
            check (touched && st.showAutomation && st.view == V::Pattern && ed.automation.isVisible(),
                   "POLAR: an effect control grabbed on the inset page is the one AUTOMATION follows; AUTOMATE opens its envelope under the pattern");
            st.showAutomation = false; ed.refreshAll(); ed.resized();
            r.proc->withLock ([&] { r.proc->player.stop(); });
        }
        // ---- the sound: visiting the pages changes nothing (two rigs, the same song, one of them through every page)
        {
            Rig a (22), b (22); setUp (a); setUp (b);
            auto& ip = b.ed->getInstruments();
            for (int k = 0; k < 3; ++k)
            {
                ip.openEqFx(); pump (5); b.ed->getMixer().openEffect (prv::instrumentSlot (0, k)); pump (5);
                ip.openParams(); pump (5); ip.openSampleEditor(); pump (5);
            }
            b.ed->setView (PaulaProcessor::EditorState::View::Pattern); pump (5);
            const auto ra = render (a), rb = render (b);
            float peak = 0; for (auto v : ra) peak = std::max (peak, std::abs (v));
            check (ra == rb && peak > 0.001f, "POLAR: the song renders bit-identically after going through EQ/FX, each insert's page, PARAMS and EDIT (" + juce::String ((int) ra.size()) + " samples, peak " + juce::String (peak, 3) + ")");
        }
        // ---- the other skins: unchanged (the MIXER's full-width page with CLOSE and BACK)
        for (int skin : { 21, 23, 0 })
        {
            const juce::String sk = skin == 21 ? "MUTATOR" : skin == 23 ? "MUTATOR HERITAGE" : "WORKBENCH";
            Rig r (skin); setUp (r);
            auto& ed = *r.ed; auto& mx = ed.getMixer(); auto& ip = ed.getInstruments();
            ip.openEqFx(); pump (5);
            const bool eq = ed.proc.editorState.view == V::Mixer && mx.showsInstrument() && ! mx.insetInWindow() && ! ed.instruments.isVisible() && keyShown (mx, "CLOSE") && keyShown (mx, "BACK");
            mx.openEffect (prv::instrumentSlot (0, 0)); pump (5);
            const bool fx = ! mx.insetInWindow() && ! ed.instruments.isVisible() && keyShown (mx, "CLOSE") && keyShown (mx, "BACK");
            check (eq && fx, sk + ": EQ/FX and its inserts' pages as before (the MIXER's full-width page, CLOSE and BACK; deferred: INTERFACE_ALIGNMENT_REGISTER.md IA-006)");
        }
    }

    // ---- Beta 3.1: PG-020, STEPPED / 8-BIT / 8CH GRIT / LED in AUDIO's list under MUTATOR and POLAR (the retro skins keep their keys)
    // (Windows candidate, owner 14 Dec 2026: "verify Windows audio device selection") the device types this build offers - the
    // ones the app's AUDIO SETTINGS window lists - each one's devices, and a device opened, run and closed where one exists.
    // A machine without a sound device (a build runner) says NOT RUN for the opening: the owner's checklist covers it
    static void audioDevices()
    {
        line ("W. AUDIO DEVICES (Windows candidate): the device types this build offers, their devices, one opened, run and closed");
        juce::AudioDeviceManager dm;
        juce::OwnedArray<juce::AudioIODeviceType> types;
        dm.createAudioDeviceTypes (types);
        juce::StringArray names;
        for (auto* t : types) names.add (t->getTypeName());
        line ("  device types: " + (names.isEmpty() ? juce::String ("none") : names.joinIntoString (", ")));
       #if JUCE_WINDOWS
        for (auto* want : { "Windows Audio", "Windows Audio (Exclusive Mode)", "Windows Audio (Low Latency Mode)", "DirectSound" })
            check (names.contains (want), juce::String ("Windows: ") + want + " offered");
        #if JUCE_ASIO
        check (names.contains ("ASIO"), juce::String ("Windows: ASIO offered (ASIO SDK ") + PRV_ASIO_SDK_VERSION + ")");
        #else
        line ("  NOT RUN  ASIO: this build has no ASIO - a Windows package without it is not distributed");
        #endif
       #else
        check (! names.contains ("ASIO") && ! names.contains ("DirectSound"), "no Windows-only device type offered on this platform");
       #endif
        bool opened = false;
        for (auto* t : types)
        {
            t->scanForDevices();
            const auto outs = t->getDeviceNames (false), ins = t->getDeviceNames (true);
            line ("  " + t->getTypeName() + ": " + juce::String (outs.size()) + " output(s)" + (outs.isEmpty() ? juce::String() : " [" + outs.joinIntoString (" | ") + "]")
                  + ", " + juce::String (ins.size()) + " input(s); default output " + juce::String (t->getDefaultDeviceIndex (false)));
            check (outs.isEmpty() || juce::isPositiveAndBelow (t->getDefaultDeviceIndex (false), outs.size()), t->getTypeName() + ": its default output is one of its outputs (or it has none)");
            // one device of the first shared type that has any: opened at 48 kHz (or its first rate), stereo, run, closed
            const bool shared = t->getTypeName() == "Windows Audio" || t->getTypeName() == "ALSA" || t->getTypeName() == "CoreAudio";
            if (opened || ! shared || outs.isEmpty()) continue;
            const int di = juce::jmax (0, t->getDefaultDeviceIndex (false));
            std::unique_ptr<juce::AudioIODevice> dev (t->createDevice (outs[di], {}));
            if (dev == nullptr) { check (false, t->getTypeName() + ": the default output " + outs[di] + " can be created"); continue; }
            const auto rates = dev->getAvailableSampleRates();
            const double rate = rates.contains (48000.0) ? 48000.0 : (rates.isEmpty() ? 0.0 : rates[0]);
            juce::BigInteger outCh; outCh.setRange (0, juce::jmin (2, dev->getOutputChannelNames().size()), true);
            const auto err = dev->open ({}, outCh, rate, dev->getDefaultBufferSize());
            if (err.isNotEmpty()) { check (false, t->getTypeName() + ": " + outs[di] + " opens (" + err + ")"); continue; }
            struct Count final : juce::AudioIODeviceCallback
            {
                std::atomic<int> blocks { 0 };
                void audioDeviceIOCallbackWithContext (const float* const*, int, float* const* o, int nOut, int n, const juce::AudioIODeviceCallbackContext&) override
                {
                    for (int c = 0; c < nOut; ++c) if (o[c] != nullptr) juce::FloatVectorOperations::clear (o[c], n);   // (silence)
                    ++blocks;
                }
                void audioDeviceAboutToStart (juce::AudioIODevice*) override {}
                void audioDeviceStopped() override {}
            } count;
            dev->start (&count);
            for (int i = 0; i < 40 && count.blocks.load() < 4; ++i) juce::Thread::sleep (25);
            const int blocks = count.blocks.load();
            dev->stop(); dev->close();
            opened = true;
            check (blocks >= 4, t->getTypeName() + ": " + outs[di] + " opened at " + juce::String (rate, 0) + " Hz, buffer " + juce::String (dev->getDefaultBufferSize())
                                + ", ran (" + juce::String (blocks) + " blocks of silence) and closed");
        }
        if (! opened) line ("  NOT RUN  opening a device: no output device here (the owner's checklist: AUDIO SETTINGS on the PC)");
    }

    static void audioDropdown()
    {
        line ("T. THE AUDIO DROPDOWN (PG-020): the playback models and the playback options in one list, no keys of their own");
        using M = prv::PaulaOptions::Model;
        for (int skin : { 22, 21 })
        {
            const juce::String sk = skin == 22 ? "POLAR: " : "MUTATOR: ";
            Rig r (skin);
            auto& ed = *r.ed; auto& o = r.proc->player.options; auto& song = r.proc->song;
            struct Entry { int id; juce::String text; bool on, enabled; };
            juce::StringArray heads;
            auto entries = [&]
            {
                std::vector<Entry> es; heads.clear();
                const auto menu = ed.buildAudioModelMenu();
                for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                {
                    const auto& i = it.getItem();
                    if (i.isSectionHeader) heads.add (i.text); else if (! i.isSeparator) es.push_back ({ i.itemID, i.text, i.isTicked, i.isEnabled });
                }
                return es;
            };
            auto entry = [&] (const juce::String& text) { for (auto& e : entries()) if (e.text == text) return e; return Entry { 0, {}, false, false }; };
            auto choose = [&] (const juce::String& text) { ed.audioMenuChosen (entry (text).id); pump (10); ed.tickModern(); };
            // ---- the toolbar
            bool hidden = true, notInMore = true;
            for (auto* b : { &ed.a500Btn, &ed.a1200Btn, &ed.a4000Btn, &ed.cleanBtn, &ed.s950Btn, &ed.s1000Btn, &ed.steppedBtn, &ed.eightBitBtn, &ed.crunchBtn, &ed.ledBtn })
            {
                hidden = hidden && ! b->isVisible();
                notInMore = notInMore && std::find (ed.viewOverflow.begin(), ed.viewOverflow.end(), b) == ed.viewOverflow.end()
                                      && std::find (ed.fileOverflow.begin(), ed.fileOverflow.end(), b) == ed.fileOverflow.end();
            }
            check (ed.audioBtn.isVisible() && hidden && notInMore, sk + "AUDIO is shown; STEPPED, 8-BIT, 8CH GRIT, LED and the six model keys are not (and are not in MORE)");
            // ---- the list: two groups, in the approved order
            juce::StringArray names; for (auto& e : entries()) names.add (e.text);
            check (heads == juce::StringArray { "PLAYBACK MODEL", "PLAYBACK OPTIONS" }
                   && names == juce::StringArray { "A500", "A1200", "A4000", "S950", "S1000", "CLEAN", "STEPPED", "8-BIT", "8CH GRIT", "LED" },
                   sk + "AUDIO's list: PLAYBACK MODEL (A500, A1200, A4000, S950, S1000, CLEAN), PLAYBACK OPTIONS (STEPPED, 8-BIT, 8CH GRIT, LED) (" + names.joinIntoString (", ") + ")");
            // ---- the models: one at a time, through the list
            {
                bool all = true; juce::String seen;
                const std::pair<const char*, M> ms[] = { { "A1200", M::A1200 }, { "A4000", M::A4000 }, { "S950", M::S950 }, { "S1000", M::S1000 }, { "CLEAN", M::Clean }, { "A500", M::A500 } };
                for (auto& [n, m] : ms)
                {
                    choose (n);
                    int ticked = 0; for (auto& e : entries()) if (e.id < 100 && e.on) ++ticked;
                    all = all && o.model == m && entry (n).on && ticked == 1 && ed.audioBtn.getButtonText().endsWith (n);
                    seen << ed.audioBtn.getButtonText().fromLastOccurrenceOf (" ", false, false) << " ";
                }
                check (all, sk + "each model chosen in the list sets the player's model, is the one ticked, and AUDIO shows it (" + seen.trim() + ")");
            }
            // ---- the options under A500: each its own switch, ticked as it is
            {
                const bool z0 = o.zeroOrderHold, e0 = o.eightBit, c0 = o.crunch8ch, l0 = song.ledFilterAtStart;
                choose ("STEPPED");  const bool z1 = o.zeroOrderHold != z0 && entry ("STEPPED").on == o.zeroOrderHold;
                choose ("8-BIT");    const bool e1 = o.eightBit != e0 && entry ("8-BIT").on == o.eightBit;
                choose ("8CH GRIT"); const bool c1 = o.crunch8ch != c0 && entry ("8CH GRIT").on == o.crunch8ch;
                choose ("LED");      const bool l1 = song.ledFilterAtStart != l0 && entry ("LED").on == song.ledFilterAtStart && r.proc->history.canUndo();
                const bool others = o.model == M::A500 && o.zeroOrderHold != z0 && o.eightBit != e0 && o.crunch8ch != c0;   // (one switch does not move another)
                check (z1 && e1 && c1 && l1 && others, sk + "A500: STEPPED, 8-BIT, 8CH GRIT and LED each switch their own setting, ticked as set; LED is undoable as before; the model stays");
                for (auto* n : { "STEPPED", "8-BIT", "8CH GRIT", "LED" }) choose (n);
                check (o.zeroOrderHold == z0 && o.eightBit == e0 && o.crunch8ch == c0 && song.ledFilterAtStart == l0, sk + "... and chosen again, each is back as it was");
            }
            // ---- each model's restrictions, as the keys had them
            {
                choose ("A500");
                const bool zA = o.zeroOrderHold, eA = o.eightBit, cA = o.crunch8ch;
                choose ("S950");
                const auto s950 = std::vector<Entry> { entry ("STEPPED"), entry ("8-BIT"), entry ("8CH GRIT"), entry ("LED") };
                const bool s950ok = s950[0].on && ! s950[0].enabled && ! s950[1].on && ! s950[1].enabled && ! s950[2].enabled && ! s950[3].enabled;
                ed.audioMenuChosen (entry ("8-BIT").id); pump (10);
                const bool inert = o.model == M::S950 && o.eightBit == eA;
                choose ("S1000");
                const bool s1000ok = ! entry ("STEPPED").on && ! entry ("STEPPED").enabled && ! entry ("8-BIT").enabled && ! entry ("8CH GRIT").enabled && ! entry ("LED").enabled;
                choose ("CLEAN");
                const bool cleanOk = entry ("STEPPED").enabled && entry ("8-BIT").enabled && ! entry ("8CH GRIT").enabled && ! entry ("8CH GRIT").on && entry ("LED").enabled;
                choose ("A500");
                const bool kept = o.zeroOrderHold == zA && o.eightBit == eA && o.crunch8ch == cA && entry ("8CH GRIT").enabled;
                check (s950ok && inert && s1000ok && cleanOk && kept,
                       sk + "the models' restrictions: S950 STEPPED on and fixed, 8-BIT / 8CH GRIT / LED greyed (choosing one does nothing); S1000 STEPPED off and fixed; "
                            "CLEAN without 8CH GRIT; back on A500 the options are as they were");
            }
            // ---- a project and saved settings loaded: the list shows what is in use
            {
                const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ui2 pg020 led.prv"); f.deleteFile();
                if (! song.ledFilterAtStart) choose ("LED");
                ed.writeSongTo (f, false); ed.finishSaving(); pump (20);
                choose ("LED");
                const bool offNow = ! entry ("LED").on;
                ed.loadSongFrom (f); pump (20); ed.refreshAll();
                const bool ledLoaded = song.ledFilterAtStart && entry ("LED").on;
                f.deleteFile();
                auto otherHeld = std::make_unique<PaulaProcessor>(); auto& other = *otherHeld; other.prepareToPlay (48000, 480);   // (NEW-031: ~1.1 MB - never on the stack)
                other.player.options.model = M::A1200; other.player.options.zeroOrderHold = false; other.player.options.eightBit = true; other.player.options.crunch8ch = false;
                juce::MemoryBlock mb; other.getStateInformation (mb);
                r.proc->setStateInformation (mb.getData(), (int) mb.getSize()); pump (20); ed.refreshAll(); ed.tickModern();
                const bool stateLoaded = entry ("A1200").on && ! entry ("STEPPED").on && entry ("8-BIT").on && ! entry ("8CH GRIT").on && ed.audioBtn.getButtonText().endsWith ("A1200");
                check (offNow && ledLoaded && stateLoaded, sk + "a project loaded (LED on in the song) and saved settings restored (A1200, STEPPED off, 8-BIT on, 8CH GRIT off): the list ticks what is in use");
            }
        }
        // ---- the retro skins keep their keys, and come back whole after MUTATOR / POLAR
        {
            Rig r (0);
            auto& ed = *r.ed;
            bool shown = true; for (auto* b : { &ed.a500Btn, &ed.s1000Btn, &ed.steppedBtn, &ed.eightBitBtn, &ed.crunchBtn, &ed.ledBtn }) shown = shown && b->isVisible();
            check (shown && ! ed.audioBtn.isVisible(), "WORKBENCH (a retro skin): the model keys and STEPPED, 8-BIT, 8CH GRIT, LED are keys as before; no AUDIO");
            bool back = true;
            for (int via : { 21, 22 })
            {
                ed.setSkin (via); ed.resized(); pump (5);
                const bool there = ed.audioBtn.isVisible() && ! ed.ledBtn.isVisible();
                ed.setSkin (0); ed.resized(); pump (5);
                back = back && there && ed.ledBtn.isVisible() && ed.steppedBtn.isVisible() && ed.a500Btn.isVisible() && ! ed.audioBtn.isVisible();
            }
            check (back, "... and after MUTATOR and POLAR the keys are back and AUDIO is gone");
        }
    }

    // ---- Beta 3.1 Test Build 2: PG-017, controlled scrolling (the ARRANGER, BLOCK and SEQUENCE)
    static void scrolling()
    {
        line ("S. SCROLLING (PG-017): wheel notches, trackpad / Magic Mouse swipes, momentum, one axis per gesture");
        auto wd = [] (float dx, float dy, bool smooth, bool inertial = false)
        {
            juce::MouseWheelDetails w; w.deltaX = dx; w.deltaY = dy; w.isReversed = false; w.isSmooth = smooth; w.isInertial = inertial; return w;
        };
       #if JUCE_MAC
        const float notch = 10.0f / 256.0f;   // (macOS: a slow notch)
       #elif JUCE_WINDOWS
        const float notch = 60.0f / 256.0f;
       #else
        const float notch = 50.0f / 256.0f;
       #endif
        {
            prv::ui::ScrollSteps ws; juce::uint32 t = 1000;
            check (ws.step (wd (0, -notch, false), t) == 1 && ws.step (wd (0, notch, false), t + 300) == -1, "a wheel notch: one step, either way");
           #if ! JUCE_MAC
            int sum = 0; for (int i = 0; i < 10; ++i) sum += ws.step (wd (0, -notch / 10.0f, false), t + 600 + (juce::uint32) i * 10);
            check (sum == 1, "ten tenths of a notch (a precision touchpad, a high-resolution wheel): one step, not ten (" + juce::String (sum) + ")");
           #endif
            int swipe = 0; for (int i = 0; i < 40; ++i) swipe += ws.step (wd (0, -0.01f, true), t + 2000 + (juce::uint32) i * 8);
            int coast = 0; for (int i = 0; i < 100; ++i) coast += ws.step (wd (0, -0.01f, true, true), t + 2400 + (juce::uint32) i * 8);
            check (swipe == 4 && coast == 0, "a trackpad swipe moves in proportion (" + juce::String (swipe) + " steps); its momentum moves nothing (" + juce::String (coast) + ")");
            check (ws.step (wd (0, -3.0f, true), t + 5000) == 3, "one huge event moves no more than three steps");
            int side = ws.step (wd (0, -0.2f, true), t + 6000);
            for (int i = 1; i < 10; ++i) side += 100 * ws.step (wd (-0.2f, -0.01f, true), t + 6000 + (juce::uint32) i * 8);
            check (side == 2, "a gesture keeps its axis: a vertical swipe that drifts sideways stays vertical (" + juce::String (side) + ")");
            check (ws.step (wd (-0.2f, 0, true), t + 7000) == 2, "... and after a pause a sideways swipe is its own");
        }
        Rig r (22);
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
        r.proc->withLock ([&] { song.sequence.assign (64, 0); });
        st.seqPos = 0; ed.setLane (true); ed.refreshAll(); ed.resized(); pump (10);
        auto& lane = ed.lane;
        const auto mid = lane.getLocalBounds().getCentre().toFloat();
        auto laneWheel = [&] (const juce::MouseWheelDetails& w) { lane.mouseWheelMove (mouseAt (lane, mid), w); };
        lane.scrollTo (0); pump (250);
        for (int i = 0; i < 60; ++i) laneWheel (wd (-0.01f, 0, true));           // a sideways swipe of about 300 points
        for (int i = 0; i < 150; ++i) laneWheel (wd (-0.01f, 0, true, true));    // and its coasting
        const int afterSwipe = lane.firstColumn();
        check (afterSwipe >= 2 && afterSwipe <= 4, "ARRANGER: a sideways trackpad swipe of about 300 points moves " + juce::String (afterSwipe)
               + " columns (" + juce::String (lane.colW(), 0) + " points each); Beta 3.1 build 1 moved two for every event: 120 and more");
        lane.scrollTo (10); pump (250);
        laneWheel (wd (0, -notch, false));
        const int down = lane.firstColumn(); pump (250);
        laneWheel (wd (0, notch, false));
        check (down == 11 && lane.firstColumn() == 10, "ARRANGER: a wheel notch, up or down, moves one column along the song (was two)");
        lane.scrollTo (10); pump (250);
        for (int i = 0; i < 60; ++i) laneWheel (wd (0, -0.01f, true));
        check (lane.firstColumn() > 10 && lane.firstColumn() <= 14, "ARRANGER: an up / down swipe moves along the song at the same calm rate (" + juce::String (lane.firstColumn() - 10) + ")");
        // BLOCK: lines
        ed.setLane (false); ed.resized(); pump (250);
        auto& pe = ed.pattern;
        st.line = 0; pe.resized();
        for (int i = 0; i < 40; ++i) pe.mouseWheelMove (mouseAt (pe, pe.getLocalBounds().getCentre().toFloat()), wd (0, -0.01f, true));
        const int lines = st.line;
        for (int i = 0; i < 150; ++i) pe.mouseWheelMove (mouseAt (pe, pe.getLocalBounds().getCentre().toFloat()), wd (0, -0.01f, true, true));
        pump (250);
        pe.mouseWheelMove (mouseAt (pe, pe.getLocalBounds().getCentre().toFloat()), wd (0, -notch, false));
        check (lines == 4 && st.line == lines + 1, "BLOCK: a swipe moves " + juce::String (lines) + " lines and its coasting none; a notch is still one line");
        pump (250);
        // SEQUENCE: rows
        auto& list = ed.sequence.list;
        r.proc->withLock ([&] { song.sequence.assign (64, 0); }); ed.refreshAll(); ed.resized(); pump (250);
        const float y0 = list.rowY (0);
        list.mouseWheelMove (mouseAt (list, list.getLocalBounds().getCentre().toFloat()), wd (0, -notch, false));
        const float rows = (y0 - list.rowY (0)) / list.rowHeight();
        check (std::abs (rows - 1.0f) < 0.01f, "SEQUENCE: a notch moves one row (" + juce::String (rows, 2) + ")");
    }

    // ---------------------------------------------------------------- K: keyboard focus (PB-010, Test Build 4, issue #5)
    // A key goes the way the window's peer sends it (JUCE ComponentPeer::handleKeyPress): to the component that has the
    // keyboard, then up through its parents until one uses it. Headless nothing has the keyboard, so the route starts at the
    // component the click gives it to. (The native route is checked on the owner's Mac in Test Build 4.)
    // (PW.4 C06) a load into an instrument that has a sound asks KEEP SETTINGS & LOAD (0) / CLEAR SETTINGS & LOAD (1) / CANCEL (2): the answer
    static bool answerLoad (PaulaEditor& ed, int a)
    {
        auto& c = ed.getChoice();
        if (! c.isVisible() || ! c.getTitle().contains ("INTO IT?")) return false;
        c.choose (a); pump (2);
        return true;
    }
    static bool route (juce::Component& from, const juce::KeyPress& k)
    {
        for (auto* c = &from; c != nullptr; c = c->getParentComponent())
            if (c->keyPressed (k)) return true;
        return false;
    }
    static void focusAudit()
    {
        line ("K. KEYBOARD FOCUS (PB-010, issue #5): the AUTOMATION list's own arrows; nothing leaks to the SEQUENCE list or the pattern");
        using K = juce::KeyPress;
        using F = PaulaProcessor::FocusSection;
        for (int skin : { 0, 21, 22 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& au = ed.automation; auto& tl = au.targetList;
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            st.showAutomation = true; st.seqPos = 2; st.block = song.sequence[2]; st.line = 0; st.track = 0; st.column = 0; st.editMode = true;
            ed.refreshAll(); ed.resized(); pump (10);
            const int n = (int) au.targets().size();
            check (au.isVisible() && n >= 4, "AUTOMATION under the pattern, its list " + juce::String (n) + " rows" + sk);
            // the owner's route: the SEQUENCE list clicked first (it has the keyboard), then a row of the AUTOMATION list
            ed.focusClicks.mouseDown (mouseAt (ed.sequence, { 10.0f, 10.0f }));
            const bool seqHad = st.focus == F::Sequence;
            ed.focusClicks.mouseDown (mouseAt (tl, { 10.0f, 10.0f }));
            tl.onClick (1, mouseAt (tl, { 10.0f, 10.0f })); pump (2);
            check (seqHad && st.focus == F::Page && au.selectedTarget() == 1, "SEQUENCE clicked, then the AUTOMATION list's row 2: the SEQUENCE list no longer has the keyboard; row 2 selected" + sk);
            const int seqBefore = st.seqPos, lenBefore = (int) song.sequence.size(), lineBefore = st.line, trackBefore = st.track, colBefore = st.column;
            const auto noteHere = [&] { return (int) song.blocks[(size_t) st.block].at (0, 0).note; };
            const int noteBefore = noteHere();
            const auto unchanged = [&] { return st.seqPos == seqBefore && (int) song.sequence.size() == lenBefore && st.line == lineBefore && st.track == trackBefore && st.column == colBefore && noteHere() == noteBefore; };
            const bool used = route (au, K (K::downKey)); const int d1 = au.selectedTarget();
            route (au, K (K::downKey)); const int d2 = au.selectedTarget();
            route (au, K (K::upKey));
            check (used && d1 == 2 && d2 == 3 && au.selectedTarget() == 2 && unchanged(),
                   "Down, Down, Up: rows 3, 4, 3 of the list; the SEQUENCE position, the song and the pattern's cursor unchanged" + sk);
            route (au, K (K::homeKey)); const int home = au.selectedTarget();
            route (au, K (K::upKey));   const int top = au.selectedTarget();
            route (au, K (K::endKey));  const int end = au.selectedTarget();
            route (au, K (K::downKey)); const int bottom = au.selectedTarget();
            route (au, K (K::pageUpKey)); const int pageUp = au.selectedTarget();
            check (home == 0 && top == 0 && end == n - 1 && bottom == n - 1 && pageUp >= 0 && pageUp < n - 1 && unchanged(),
                   "Home, Up at the top, End, Down at the bottom, Page Up: the list stops at its ends and pages; nothing else moves" + sk);
            bool allUsed = true;
            for (int code : { K::deleteKey, K::leftKey, K::rightKey, K::tabKey }) allUsed = route (au, K (code)) && allUsed;
            check (allUsed && unchanged(), "Delete (no point picked), Left, Right, Tab in AUTOMATION: no SEQUENCE position taken out, the note under the pattern's cursor kept, nothing moved" + sk);
            au.setAutomatedOnly (true); pump (2);
            const bool empty = au.targets().empty();
            const bool emptyUsed = route (au, K (K::downKey)) && route (au, K (K::upKey));
            check (empty && emptyUsed && unchanged(), "AUTOMATED ONLY with nothing automated: an empty list; Down / Up stay in it and move nothing else" + sk);
            au.setAutomatedOnly (false); pump (2);
            // explicit navigation gives the pattern its keys back
            ed.focusClicks.mouseDown (mouseAt (ed.pattern, { 300.0f, 300.0f }));
            route (ed.pattern, K (K::downKey));
            check (st.focus == F::Page && st.line == lineBefore + 1, "a click in the pattern: Down moves the pattern's cursor again" + sk);
            st.editMode = false; st.showAutomation = false; ed.refreshAll(); ed.resized();
        }
        // (PB-010 audit, confirmed routes) keys from a plug-in's window, the NOTES panel and a name box's Tab
        for (int skin : { 0, 22 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
            const juce::String sk = " (skin " + juce::String (skin) + ")";
            st.seqPos = 2; st.block = song.sequence[2]; st.line = 0; st.track = 0; st.column = 0; st.editMode = true;
            ed.refreshAll(); pump (5);
            const auto lenBefore = song.sequence.size();
            const int blockBefore = st.block;
            // a plug-in's window in front, the SEQUENCE list (then BLOCK) last clicked: its keys never edit the section
            ed.focusClicks.mouseDown (mouseAt (ed.sequence, { 10.0f, 10.0f }));
            if (r.proc->pluginHost.onWindowKey) r.proc->pluginHost.onWindowKey (K (K::backspaceKey));
            pump (2);
            const bool seqKept = song.sequence.size() == lenBefore;
            ed.focusClicks.mouseDown (mouseAt (ed.blockPanel, { 4.0f, 4.0f }));
            if (r.proc->pluginHost.onWindowKey) r.proc->pluginHost.onWindowKey (K (K::rightKey));
            pump (2);
            check (r.proc->pluginHost.onWindowKey != nullptr && seqKept && st.block == blockBefore,
                   "a plug-in's window in front: Backspace with the SEQUENCE list last clicked takes no position out; Right with BLOCK picks no other block" + sk);
            ed.focusClicks.mouseDown (mouseAt (ed.pattern, { 300.0f, 300.0f }));
            // NOTES open over the pattern, the keyboard in the panel: Delete, Tab, an arrow and a note key change nothing behind it
            const auto noteHere = [&] { return (int) song.blocks[(size_t) st.block].at (0, 0).note; };
            const int noteBefore = noteHere(), lineBefore = st.line, trackBefore = st.track;
            ed.openNotes (false); pump (5);
            ed.focusClicks.mouseDown (mouseAt (ed.notes, { 2.0f, 2.0f }));
            bool notesUsed = true;
            for (auto key : { K (K::deleteKey), K (K::tabKey), K (K::downKey), K ('q', juce::ModifierKeys(), 'q') }) notesUsed = route (ed.notes, key) && notesUsed;
            check (ed.notes.isVisible() && notesUsed && noteHere() == noteBefore && st.line == lineBefore && st.track == trackBefore && song.sequence.size() == lenBefore,
                   "NOTES has the keyboard: Delete, Tab, Down and a note key stay there; the note under the pattern's cursor, the cursor and the song unchanged" + sk);
            route (ed.notes, K (K::escapeKey)); pump (5);
            // a name being typed (the song's name in place): Tab stays in the box
            ed.renameSongInPlace(); pump (5);
            const bool boxOpen = ed.songNameEdit != nullptr && ed.songNameEdit->isVisible();
            const bool tabUsed = boxOpen && route (*ed.songNameEdit, K (K::tabKey));
            check (boxOpen && tabUsed && st.track == trackBefore && st.line == lineBefore, "the song's name being typed: Tab stays in the box; the pattern's cursor stays on its track" + sk);
            ed.songNameEdit.reset();
            st.editMode = false; ed.refreshAll();
        }
    }
    // ---------------------------------------------------------------- T: the TABLE key (PG-023, Test Build 4, issue #7)
    static void tableNav()
    {
        line ("T. TABLE KEY ON POLAR'S BOTTOM ROW (PG-023, issue #7): one click to the TABLE page, lit while open; Cmd+9 and the other skins kept");
        using V = PaulaProcessor::EditorState::View;
        using F = PaulaProcessor::FocusSection;
        for (auto size : { juce::Point<int> (1440, 940), juce::Point<int> (1280, 800), juce::Point<int> (2560, 1440) })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            auto& key = ed.tableNavBtn;
            const auto kb = key.getBounds();
            bool apart = true, sameRow = true;
            for (auto* other : std::initializer_list<juce::Component*> { &ed.audioBtn, &ed.viewBtn, &ed.panelsBtn, &ed.skinBtn, &ed.specBtn, &ed.fx2Btn,
                                                                         &ed.autoBtn, &ed.recAutoBtn, &ed.radioBtn, &ed.viewMoreBtn })
            {
                if (! other->isVisible()) continue;
                apart = apart && ! other->getBounds().intersects (kb);
                sameRow = sameRow && other->getY() == kb.getY() && other->getHeight() == kb.getHeight();
            }
            const bool radioShown = ed.radioBtn.isVisible() && ed.audioBtn.isVisible() && ed.viewMoreBtn.isVisible();
            check (key.isVisible() && ed.getLocalBounds().contains (kb) && kb.getWidth() > 0 && apart && sameRow && radioShown,
                   "TABLE is a key of the bottom row: inside the window, overlapping nothing, the row's height; AUDIO, RADIO and MORE still shown" + sz);
            // the SEQUENCE list had the keyboard: the page takes it when TABLE opens, so no key edits the SEQUENCE or the pattern
            ed.focusClicks.mouseDown (mouseAt (ed.sequence, { 10.0f, 10.0f }));
            st.instrument = 1; ed.refreshAll(); pump (2);
            const auto lenBefore = r.proc->song.sequence.size();
            key.onClick(); pump (5);
            check (st.view == V::Table && key.getToggleState() && ed.tablePage.isVisible() && st.instrument == 1 && st.focus == F::Page,
                   "one click: the TABLE page, the key lit, the instrument picked kept (02), the keyboard the page's" + sz);
            key.onClick(); pump (5);
            check (st.view == V::Pattern && ! key.getToggleState() && r.proc->song.sequence.size() == lenBefore, "a second click goes back to the pattern; the key goes out; the song unchanged" + sz);
            ed.keyPressed (juce::KeyPress ('9', juce::ModifierKeys::commandModifier, 0)); pump (5);
            const bool cmd9 = st.view == V::Table && key.getToggleState();
            ed.keyPressed (juce::KeyPress ('9', juce::ModifierKeys::commandModifier, 0)); pump (5);
            check (cmd9 && st.view == V::Pattern, "Cmd+9 still opens and closes the TABLE page, and lights the key" + sz);
        }
        for (int skin : { 0, 21 })
        {
            Rig r (skin);
            check (! r.ed->tableNavBtn.isVisible(), "skin " + juce::String (skin) + ": no TABLE key (POLAR-first; Cmd+9 and the instrument's right-click as before)");
        }
        {
            Rig r (22); r.ed->setSkin (0); r.ed->resized(); pump (5);
            const bool gone = ! r.ed->tableNavBtn.isVisible();
            r.ed->setSkin (22); r.ed->resized(); pump (5);
            check (gone && r.ed->tableNavBtn.isVisible(), "POLAR to a retro skin and back: the key goes and comes back with POLAR");
        }
    }
    // ---- Beta 3.1 Test Build 4: PG-023 / PF-027 / PF-026, the TABLE page's two views (INSTRUMENT TABLE, TABLE BANK) and its ? help
    // (Test Build 6, WP1) a TABLE row's FX command entered as in the pattern: the shared EFFECT COMMANDS window, the registry's
    // names, the TABLE's meanings, CLEAR, undo; the pattern's window still lists the whole registry
    static void tableCommandEntry()
    {
        line ("TB10. TABLE COMMAND ENTRY (Test Build 6, WP1): the pattern's command window in a TABLE row; registry names; CLEAR; undo");
        for (auto size : { juce::Point<int> { 1024, 700 }, juce::Point<int> { 1440, 940 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& tp = ed.tablePage;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            st.instrument = 0; ed.refreshAll();
            ed.tableNavBtn.onClick(); pump (5);
            const auto& tl = prv::tableCommandList (song.tableCommands2);   // (a new song: NEW TABLE COMMANDS on)
            bool allRun = true, registryNames = true;
            for (size_t i = 0; i < tl.size(); ++i)
            {
                allRun = allRun && prv::tableSupports (tl[i].cmd, tl[i].param, song.tableCommands2);
                if (tl[i].cmd == prv::kCmdHop) continue;
                bool found = false;
                for (const auto& c : prv::commandList()) found = found || (juce::String (c.code) == tl[i].code && juce::String (c.name) == tl[i].name);
                registryNames = registryNames && found;
            }
            check (! tl.empty() && tl[0].cmd == prv::kCmdHop && allRun && registryNames,
                   "the TABLE's command list: HOP, then registry entries a table runs, under the registry's own names" + sz);
            tp.showFxMenu (2, 0); pump (3);
            check (tp.picker != nullptr && tp.picker->isVisible() && tp.picker->getParentComponent() == &ed && ed.getLocalBounds().contains (tp.picker->getBounds())
                   && tp.picker->getBounds().getY() >= tp.getY() && ed.getIndexOfChildComponent (tp.picker.get()) > ed.getIndexOfChildComponent (&tp)
                   && tp.picker->entries == &tl && tp.picker->cmds().size() == tl.size(),
                   "right-click on FX1 opens the pattern's EFFECT COMMANDS window over the window (in front, from the page's top), listing the table's commands" + sz);
            int e9 = -1;
            for (int i = 0; i < (int) tl.size(); ++i) if (tl[(size_t) i].cmd == 0xE && (tl[(size_t) i].param >> 4) == 0x9) e9 = i;
            const auto undo0 = r.proc->history.undoCount();
            tp.picker->pick (e9); pump (2);
            const auto& rw = song.instruments[0].table.rows[2];
            check (e9 >= 0 && rw.cmd == 0xE && rw.param == 0x90 && ! tp.picker->isVisible() && r.proc->history.undoCount() == undo0 + 1,
                   "picking RETRIGGER puts E90 in row 02 FX1 (the table's starting value), closes the window, one undo step" + sz);
            tp.showFxMenu (2, 0); pump (2);
            check (tp.picker->highlighted() == e9 && tp.picker->describe != nullptr && tp.picker->describe (0xE, 0x93).contains ("ONCE, ON THIS ROW"),
                   "opened again on that cell: RETRIGGER highlighted; its line gives the TABLE meaning (E93 once on the row)" + sz);
            tp.picker->keyPressed (juce::KeyPress (juce::KeyPress::deleteKey)); pump (2);
            check (rw.cmd == 0 && rw.param == 0 && ! tp.picker->isVisible(), "DEL in the window clears the command" + sz);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            check (rw.cmd == 0xE && rw.param == 0x90, "undo brings it back" + sz);
            tp.showFxMenu (3, 1); pump (2);
            tp.picker->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (2);
            check (! tp.picker->isVisible() && song.instruments[0].table.rows[3].fx2Empty(), "ESC goes back and writes nothing" + sz);
            // typing keeps the table's starting values (the help: E gives E90, L L80, > >00)
            tp.row = 5; tp.col = 2; tp.digit = 0; tp.typeKey ('E');
            const bool e = song.instruments[0].table.rows[5].cmd == 0xE && song.instruments[0].table.rows[5].param == 0x90;
            tp.row = 6; tp.col = 2; tp.digit = 0; tp.typeKey ('S');
            const bool sv = song.instruments[0].table.rows[6].param == 0x01;
            tp.row = 7; tp.col = 2; tp.digit = 0; tp.typeKey ('X');
            const bool xv = song.instruments[0].table.rows[7].param == 0x12;
            check (e && sv && xv, "typed command characters keep the table's starting values (E90, S01, X12)" + sz);
            // (Test Build 6, D1: E40 and X03 run in a table with NEW TABLE COMMANDS on; E50 never does)
            check (prv::describeTableCommand (0xE, 0x40, false).find ("NEW TABLE COMMANDS IS OFF") != std::string::npos
                   && prv::describeTableCommand (prv::cmdLetter ('X'), 0x03, false).find ("NEW TABLE COMMANDS IS OFF") != std::string::npos
                   && prv::describeTableCommand (0xE, 0x50, false).find ("NOT USED IN A TABLE") != std::string::npos
                   && prv::describeTableCommand (0xE, 0x50, true).find ("NOT USED IN A TABLE") != std::string::npos
                   && prv::describeTableCommand (0xE, 0x40, true).find ("NOT USED") == std::string::npos
                   && prv::describeTableCommand (prv::cmdLetter ('X'), 0x03, true).find ("NOT USED") == std::string::npos
                   && prv::describeTableCommand (prv::cmdLetter ('X'), 0x12).find ("NOT USED") == std::string::npos,
                   "the cell help says which commands do nothing in a table (E50 ever; E40 / X03 while NEW TABLE COMMANDS is off), and not of ones that do" + sz);
            // (Test Build 6, D1) NEW COMMANDS: the song's switch - on for a new song; a song from before that holds a new command
            // opens off (here: set off); turning it on is one undo step; the window's list follows it
            check (tp.newCmdsBtn.isVisible() && song.tableCommands2 && tp.getLocalBounds().contains (tp.newCmdsBtn.getBounds()),
                   "NEW COMMANDS shown on the TABLE page, on for a new song" + sz);
            song.tableCommands2 = false; tp.repaint(); pump (2);
            tp.showFxMenu (8, 0); pump (2);
            const auto offRows = tp.picker->cmds().size();
            tp.closeCommandMenu(); pump (1);
            const auto undoSw = r.proc->history.undoCount();
            tp.newCmdsBtn.onClick(); pump (2);
            tp.showFxMenu (8, 0); pump (2);
            const auto onRows = tp.picker->cmds().size();
            tp.closeCommandMenu(); pump (1);
            const bool onNow = song.tableCommands2 && tp.newCmdsBtn.getToggleState() && r.proc->history.undoCount() == undoSw + 1;
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            check (onNow && ! song.tableCommands2 && offRows == prv::tableCommandList (false).size() && onRows == prv::tableCommandList (true).size() && onRows > offRows,
                   "NEW COMMANDS on: one undo step, the window lists the new commands too; undo turns it off again" + sz);
            song.tableCommands2 = true;
            ed.setView (PaulaProcessor::EditorState::View::Pattern); pump (3);
            ed.getPattern().openCommandMenu (0, 0, 1); pump (3);
            check (ed.getPattern().picker != nullptr && ed.getPattern().picker->entries == nullptr && ed.getPattern().picker->cmds().size() == prv::commandList().size(),
                   "the pattern's window still lists the whole registry" + sz);
            ed.getPattern().closeCommandMenu(); pump (2);
        }
    }

    // (Test Build 6, WP4 / PG-027; rule changed by Production Workflow D1, owner 20 Dec 2026, superseding D4 option B's one 12-unit
    // size) adaptive knobs: one size within an effect, between kFxDialMin and kFxDialMax units, an effect with fewer controls never
    // smaller than one with more (DIMENSION's 3 larger than VAST's 12 at 1440 x 940); nothing overlapping, inside the page, clear of
    // the modulation section; the accent module round it
    static void fxDeviceStandard()
    {
        line ("TB11. BUILT-IN FX DEVICE STANDARD (WP4 / PG-027; Production Workflow D1 / PG-028): adaptive knobs within limits, rows, accents");
        // (M-5, owner 24 Dec 2026) the V4 default: the focused FX page above the fixed dock, at every size; and the page beside the panels (the earlier
        // layout, kept in the code) at 1440 x 940, where room is short enough for D1's "a complex one smaller where it must" to show
        struct Case { juce::Point<int> size; bool beside; };
        for (auto c : { Case { { 1024, 700 }, false }, Case { { 1440, 940 }, false }, Case { { 2560, 1440 }, false }, Case { { 1440, 940 }, true } })
        {
            const auto size = c.size;
            const juce::ScopedValueSetter<bool> layout (prv::ui::modV4Default(), ! c.beside);
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& mx = ed.getMixer();
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + (c.beside ? ", the page beside the panels)" : ", the focused page)");
            bool aboveDock = true;
            float dial = -1.0f; int cellW = -1, cellH = -1;
            bool same = true, apart = true, inside = true, framed = true, limits = true, clearOfMods = true;
            int rowsVast = 0;
            std::map<prv::FxType, float> unitsOf;
            for (auto t : { prv::FxType::Dimension, prv::FxType::Filter, prv::FxType::Flanger, prv::FxType::DubDelay, prv::FxType::Vast })
            {
                r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (prv::instrumentSlot (0, 0)), t); });
                r.proc->updateMixerEffects();
                st.instrument = 0; ed.refreshAll();
                ed.getInstruments().openEqFx(); pump (5);
                mx.openEffect (prv::instrumentSlot (0, 0)); pump (5);
                std::vector<juce::Rectangle<int>> boxes;
                std::set<int> tops;
                dial = -1.0f;   // (one size within an effect)
                const int n = (int) prv::fxParams (t).size();
                for (int i = 0; i < n; ++i)
                {
                    const bool tog = prv::fxParams (t)[(size_t) i].toggle;
                    const auto b = tog ? mx.paramToggle[i]->getBounds() : mx.param[i]->getBounds();
                    boxes.push_back (b);
                    inside = inside && mx.getLocalBounds().contains (b) && ! b.isEmpty();
                    if (tog) continue;
                    tops.insert (b.getY());
                    const float d = mx.param[i]->dialPx * prv::ui::Theme::px;
                    if (dial < 0) { dial = d; cellW = b.getWidth(); cellH = b.getHeight(); }
                    same = same && std::abs (d - dial) < 0.01f && b.getWidth() == cellW && b.getHeight() == cellH;
                }
                for (size_t i = 0; i < boxes.size(); ++i) for (size_t j = i + 1; j < boxes.size(); ++j) apart = apart && ! boxes[i].intersects (boxes[j]);
                framed = framed && ! mx.fxKnobGrid.isEmpty();
                if (! c.beside) aboveDock = aboveDock && ed.bankDock.isVisible() && ed.bankDock.bank() == 0 && mx.getBounds().getBottom() <= ed.bankDock.getY() && ! ed.sequence.isVisible();
                if (mx.devMods->isVisible()) clearOfMods = clearOfMods && ! mx.devMods->getBounds().intersects (mx.fxKnobGrid);
                if (t == prv::FxType::Vast) rowsVast = (int) tops.size();
                const float units = dial / prv::ui::Theme::px;
                unitsOf[t] = units;
                limits = limits && units <= prv::ui::MixerPage::kFxDialMax + 0.01f && units >= prv::ui::MixerPage::kFxDialMin * 0.5f - 0.01f;
            }
            juce::String table;
            for (auto& [t, u] : unitsOf) table << juce::String (prv::fxName (t)) << " " << juce::String (u, 1) << "  ";
            check (same && limits, "each effect's knobs one size, every effect between " + juce::String (prv::ui::MixerPage::kFxDialMin * 0.5f, 0) + " (window-shrunk minimum) and "
                   + juce::String (prv::ui::MixerPage::kFxDialMax, 0) + " units: " + table + sz);
            check (unitsOf[prv::FxType::Dimension] >= unitsOf[prv::FxType::Filter] - 0.01f && unitsOf[prv::FxType::Filter] >= unitsOf[prv::FxType::Vast] - 0.01f,
                   "fewer controls, knobs never smaller (DIMENSION >= FILTER >= VAST): " + table + sz);
            if (! c.beside) check (aboveDock, "the effect's page above the fixed dock (instrument 01's bank), the panels hidden while it's open (M-5)" + sz);
            if (c.beside) check (unitsOf[prv::FxType::Dimension] > unitsOf[prv::FxType::Vast] + 0.4f && unitsOf[prv::FxType::Dimension] > 12.0f,
                                       "at 1440 x 940 DIMENSION's 3 knobs are larger than VAST's 12 and than D4-B's old 12 units (D1): " + table + sz);
            check (apart && inside && framed && clearOfMods && rowsVast >= 1, "controls in rows (VAST on " + juce::String (rowsVast) + "), none overlapping, all inside the page, clear of the modulation section, a module round them" + sz);
            check (prv::ui::MixerPage::fxAccent (prv::FxType::Delay, juce::Colours::cyan) != prv::ui::MixerPage::fxAccent (prv::FxType::Reverb, juce::Colours::cyan)
                   && prv::ui::MixerPage::fxAccent (prv::FxType::Filter, juce::Colours::cyan) == juce::Colours::cyan,
                   "the module accents differ by kind (delays blue, reverbs violet; filters the POLAR cyan)" + sz);
        }
    }

    // (Test Build 6, D7; TB6 CP2 review s6) the TREMOLO's rhythmic GATE on POLAR's FX device: GATE, STEPS, SWING and SMOOTH as
    // standard knobs among the others, its 32 steps never a knob or a target, its mode never automated; switching one on
    // switches the song's GATEs on (v41) - and a song from before doesn't play one
    static void tremoloGate (const juce::File& out)
    {
        line ("TB12. TREMOLO RHYTHMIC GATE (Test Build 6, D7): its controls on the FX device, its hidden steps, the song's switch");
        Rig r (22, 1440, 940);
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& mx = ed.getMixer();
        r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::Tremolo); });
        r.proc->updateMixerEffects();
        st.instrument = 0; ed.refreshAll();
        ed.getInstruments().openEqFx(); pump (5);
        mx.openEffect (prv::instrumentSlot (0, 0)); pump (5);
        const auto& ps = prv::fxParams (prv::FxType::Tremolo);
        bool shown = true, sameSize = true, apart = true;
        std::vector<juce::Rectangle<int>> boxes;
        for (int i = 0; i < 10; ++i)
        {
            const bool tog = ps[(size_t) i].toggle;
            shown &= tog ? mx.paramToggle[i]->isVisible() : mx.param[i]->isVisible();
            const auto b = tog ? mx.paramToggle[i]->getBounds() : mx.param[i]->getBounds();
            if (! tog) sameSize &= b.getWidth() == mx.param[0]->getWidth() && b.getHeight() == mx.param[0]->getHeight();
            for (const auto& o : boxes) apart &= ! o.intersects (b);
            boxes.push_back (b);
        }
        check (shown, "TREMOLO shows its 10 controls: MODE .. STEREO, then GATE, STEPS, SWING, SMOOTH");
        check (sameSize && apart, "the GATE's knobs are the device's standard size, none overlapping");
        check (! mx.param[prv::kGatePatA]->isVisible() && ! mx.param[prv::kGatePatB]->isVisible()
               && ! mx.paramToggle[prv::kGatePatA]->isVisible() && ! mx.paramToggle[prv::kGatePatB]->isVisible(), "the GATE's 32 steps are not knobs");
        check (! ps[(size_t) prv::kGateMode].target() && ! ps[(size_t) prv::kGatePatA].target() && ps[(size_t) prv::kGateSteps].target(),
               "the GATE's mode and steps are no automation or modulation target; STEPS, SWING and SMOOTH are");
        check (mx.param[prv::kGateMode]->format (1.0f / 3.0f) == "LOOP" && mx.param[prv::kGateSteps]->format (1.0f) == "32", "GATE reads LOOP, STEPS 32");
        check (! r.proc->song.mixer.gateOn && ! r.proc->song.needsV41(), "a new song's GATEs are off until one is switched on (saved as before)");
        mx.param[prv::kGateMode]->onChange (1.0f / 3.0f); pump (2);
        check (r.proc->song.mixer.gateOn && prv::gateMode (r.proc->song.mixer.slot (prv::instrumentSlot (0, 0)).p) == 1 && r.proc->song.needsV41(),
               "switching GATE to LOOP switches the song's GATEs on (saved as v41)");
        if (out != juce::File()) { auto img = ed.createComponentSnapshot (ed.getLocalBounds()); juce::FileOutputStream os (out.getChildFile ("tb12_tremolo_gate_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os); }
    }

    // (Test Build 6, D8: 32 modulators, owner, 13 Dec 2026) the MODULATION page: 1-16 and 17-32 each reachable, each bank's count
    // shown, every modulator editable with undo and redo, the full set reported and nothing taken over, at three sizes
    static void modCapacity (const juce::File& out)
    {
        line ("TB13. 32 MODULATORS (Test Build 6, D8): the MODULATION page's banks, editing 17-32, undo / redo, the full set");
        for (auto size : { juce::Point<int> { 1280, 800 }, juce::Point<int> { 1440, 940 }, juce::Point<int> { 2560, 1440 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& mx = ed.getMixer(); auto& song = r.proc->song;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            ed.setView (PaulaProcessor::EditorState::View::Mixer); pump (3);
            mx.showMods (0); pump (5);
            auto& mp = mx.modPageView();
            check (prv::kMods == 32 && mp.kModBanks == 2 && mp.shownBank() == 0 && mp.modButtonShown (0) && mp.modButtonShown (15) && ! mp.modButtonShown (16),
                   "the list shows 1-16, with 17-32 a bank away" + sz);
            check (mp.bankButtonText (0) == "1-16: NONE" && mp.bankButtonText (1) == "17-32: NONE", "each bank says how many of its modulators are in use" + sz);
            // every control inside the page, none overlapping (the banks' row added above the 16)
            {
                std::vector<juce::Component*> shown;
                for (auto* c : mp.getChildren()) if (c->isVisible()) shown.push_back (c);
                bool inside = true, apart = true;
                for (size_t i = 0; i < shown.size(); ++i)
                {
                    inside = inside && mp.getLocalBounds().contains (shown[i]->getBounds()) && shown[i]->getHeight() > 0;
                    for (size_t j = i + 1; j < shown.size(); ++j) apart = apart && ! shown[i]->getBounds().intersects (shown[j]->getBounds());
                }
                check (inside && apart, "every control inside the page, none overlapping" + sz);
            }
            // 17, 31 and 32: picked from the list, given a source, a target and an amount; undo takes each back, redo returns it
            for (int m : { 16, 30, 31 })
            {
                mp.select (m); pump (2);
                check (mp.shownBank() == 1 && mp.modButtonShown (m) && ! mp.modButtonShown (0) && mp.selected() == m, "MOD " + juce::String (m + 1) + " selected: the 17-32 bank shown" + sz);
                const auto undo0 = r.proc->history.undoCount();
                mp.setSource (prv::ModSource::Lfo); pump (2);
                prv::ModRoute rt; rt.target = prv::instrumentSlot (0, 0); rt.param = 0; rt.amount = 0.4f; rt.name = "MOD TEST";
                mp.addRoute (rt); pump (2);
                check (song.mixer.mods.mod[m].source == prv::ModSource::Lfo && song.mixer.mods.mod[m].routes() == 1 && r.proc->history.undoCount() == undo0 + 2
                       && mp.modButtonText (m).startsWith (juce::String (m + 1)), "MOD " + juce::String (m + 1) + ": a source and a target, each an undo step" + sz);
                if (m == 16)
                {
                    // (owner, 13 Dec 2026) POLAR: the FX device's design - knobs and keys, the AMOUNT a bipolar knob, no sliders
                    bool knobs = true;
                    const auto& ps = prv::modParams (prv::ModSource::Lfo);
                    for (int i = 0; i < (int) ps.size(); ++i) if (! ps[(size_t) i].toggle) knobs &= mp.paramIsKnob (i);
                    check (knobs && mp.amountIsKnob (0), "the MODULATION page's controls and AMOUNT are the effects' 12-unit knobs, no sliders" + sz);
                }
                r.proc->history.undo(); r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (! song.mixer.mods.mod[m].on() && song.mixer.mods.mod[m].routes() == 0, "MOD " + juce::String (m + 1) + ": undo takes both back" + sz);
                r.proc->history.redo(); r.proc->history.redo(); ed.refreshAll(); pump (2);
                check (song.mixer.mods.mod[m].source == prv::ModSource::Lfo && song.mixer.mods.mod[m].routes() == 1, "MOD " + juce::String (m + 1) + ": redo returns them" + sz);
            }
            check (mp.bankButtonText (1) == "17-32: 3 ON" && song.needsV41(), "17-32's count shows 3 in use; the song is saved as v41" + sz);
            {
                // (WP7 / D3) the song's SMOOTH FX MOVES under the list: on for a new song; the key switches it, an undo step
                const bool was = song.mixer.fxSmooth;
                const auto u = r.proc->history.undoCount();
                mp.smoothKey().triggerClick(); settle();
                const bool flipped = song.mixer.fxSmooth == ! was && r.proc->history.undoCount() == u + 1 && mp.smoothKey().getButtonText().contains (was ? "OFF" : "ON");
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                check (was && flipped && song.mixer.fxSmooth == was && mp.smoothKey().isVisible(), "SMOOTH FX MOVES: on for a new song, the key switches it (an undo step)" + sz);
            }
            // the bank buttons switch the list, and selecting 1 brings back 1-16
            mp.select (0); pump (2);
            check (mp.shownBank() == 0 && mp.modButtonShown (0) && ! mp.modButtonShown (16), "MOD 1 selected: 1-16 shown again" + sz);
            // all 32 in use: the page says so, nothing is free, and the next new modulator is refused rather than taking one over
            r.proc->withLock ([&] { for (int m = 0; m < prv::kMods; ++m) if (! song.mixer.mods.mod[m].on()) prv::initModulator (song.mixer.mods.mod[m], prv::ModSource::Random); });
            ed.refreshAll(); mp.refresh(); pump (3);
            const auto all = song.mixer.mods;
            check (song.mixer.mods.used() == 32 && song.mixer.mods.firstFree() < 0 && mp.capacityText() == "ALL 32 IN USE: CLEAR ONE"
                   && mp.bankButtonText (0) == "1-16: 16 ON" && mp.bankButtonText (1) == "17-32: 16 ON", "all 32 in use: the page says so" + sz);
            check (song.mixer.setUpDuck (0, 0x6u, 0.5f, 100.0f) == -1 && song.mixer.mods == all, "with all 32 in use, a new modulator takes none over" + sz);
            // CLEAR frees exactly the one cleared; the rest and their routes stay
            mp.select (24); pump (2);
            mp.setSource (prv::ModSource::Off); pump (2);
            bool rest = true; for (int m = 0; m < prv::kMods; ++m) if (m != 24) rest &= song.mixer.mods.mod[m] == all.mod[m];
            check (song.mixer.mods.firstFree() == 24 && rest && mp.capacityText().isEmpty(), "clearing MOD 25 frees that one only; the page no longer says full" + sz);
            if (out != juce::File() && size.x == 1440)
            {
                mp.select (31); pump (3);
                auto img = ed.createComponentSnapshot (ed.getLocalBounds());
                juce::FileOutputStream os (out.getChildFile ("tb13_modulation_32_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os);
            }
        }
    }

    // (Test Build 6, WP8) POLAR's device modulation section and the TREMOLO GATE's step editor: tabs as the effect supports,
    // a tab a view of a song modulator (the MODULATION page edits the same one), graphs from the engine, every edit an undo
    // step, nothing taken over when all 32 are in use, removing keeps routes used elsewhere; at two sizes
    static void deviceMods (const juce::File& out)
    {
        line ("TB14. DEVICE MODULATION PANELS AND THE GATE'S STEPS (Test Build 6, WP8): views of the song's modulators");
        // (M-5, owner 24 Dec 2026) the TB6 section is folded away by POLAR's V4 default (below); its code is kept and checked here in the earlier
        // layout, until the owner retires it - the song's modulators it showed stay on the MODULATION page (SONG MODULATORS, checked after)
        {
        const juce::ScopedValueSetter<bool> earlierLayout (prv::ui::modV4Default(), false);
        for (auto size : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 1280, 800 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& mx = ed.getMixer(); auto& song = r.proc->song;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            const int slot = prv::instrumentSlot (0, 0);
            r.proc->withLock ([&] { prv::initFxSlot (song.mixer.slot (slot), prv::FxType::Filter); });
            r.proc->updateMixerEffects();
            st.instrument = 0; ed.refreshAll();
            ed.getInstruments().openEqFx(); pump (5);
            mx.openEffect (slot); pump (5);
            auto& dp = mx.deviceModPanel();
            check (dp.isVisible() && dp.tabs().size() == 6 && dp.slot() == slot, "FILTER on an instrument's insert: the section with LFO 1 / 2, ENV 1 / 2, FOLLOWER, STEP" + sz);
            // laid out under the knobs, inside the page, overlapping none of them
            {
                bool apart = true, inside = mx.getLocalBounds().contains (dp.getBounds());
                for (int i = 0; i < prv::kFxParams; ++i)
                    if (mx.param[i]->isVisible()) apart &= ! mx.param[i]->getBounds().intersects (dp.getBounds());
                check (inside && apart && dp.getHeight() >= dp.preferredHeight() - 2, "the section sits under the knobs, inside the page, at its full height" + sz);
            }
            const auto targets = prv::deviceTargets (prv::FxType::Filter);
            const int free0 = song.mixer.mods.firstFree();
            dp.selectTab (prv::DeviceTab::Lfo1); pump (2);
            const auto undo0 = r.proc->history.undoCount();
            check (dp.modulator() < 0 && dp.addModulator (targets[0]), "LFO 1: ADD takes a free modulator" + sz);
            const int m = dp.modulator();
            check (m == free0 && song.mixer.mods.mod[m].source == prv::ModSource::Lfo && song.mixer.mods.mod[m].routes() == 1
                   && song.mixer.mods.mod[m].route[0].target == slot && r.proc->history.undoCount() == undo0 + 1,
                   "MOD " + juce::String (m + 1) + " is LFO 1 here: one route to the control, one undo step" + sz);
            check (dp.knobNames().contains ("RATE") && dp.knobNames().contains ("OFFSET") && dp.knobNames().contains ("DELAY") && dp.knobNames().contains ("FADE")
                   && dp.keyNames().contains ("SYNC") && dp.keyNames().contains ("UNIPOLAR") && dp.keyNames().contains ("DRAWN"),
                   "LFO 1 shows RATE, PHASE, OFFSET, DELAY, FADE, SYNC, the trigger, UNIPOLAR, DRAWN" + sz);
            check (dp.graph().isVisible() && dp.graph().mode() == prv::ui::ModGraph::Mode::Lfo && dp.graph().curve().size() > 10, "its graph: one cycle of the wave" + sz);
            // the panel and the MODULATION page: the same settings
            dp.setParam (1, 0.25f, false); pump (2);
            check (song.mixer.mods.mod[m].p[1] == 0.25f, "RATE on the panel sets the song's modulator" + sz);
            mx.showMods (m); pump (3);
            auto& mp = mx.modPageView();
            check (mp.selected() == m && mp.modButtonText (m).contains ("LFO"), "the MODULATION page shows the same modulator (MOD " + juce::String (m + 1) + ")" + sz);
            r.proc->withLock ([&] { song.mixer.mods.mod[m].p[1] = 0.6f; });
            mx.openEffect (slot); pump (5);
            check (dp.knobNamed ("RATE") != nullptr && std::abs (dp.knobNamed ("RATE")->value - 0.6f) < 1e-6f, "a change made elsewhere shows on the panel" + sz);
            // the route's AMOUNT knob (bipolar), its polarity, BYPASS, the trigger, DRAWN, OFFSET: each an undo step
            int mine[prv::kModRoutes];
            prv::deviceRoutes (song.mixer.mods.mod[m], slot, mine);
            dp.setRouteAmount (mine[0], 0.7f, false);
            dp.invertRoute (mine[0]);
            check (std::abs (song.mixer.mods.mod[m].route[mine[0]].amount + 0.7f) < 1e-6f, "AMOUNT and its polarity" + sz);
            dp.setBypass (true); pump (2);
            check (song.mixer.mods.mod[m].x.bypass && song.mixer.mods.mod[m].routes() == 1 && mx.modPageView().modButtonText (m).contains ("(OFF)") && song.needsV41(),
                   "BYPASS: kept with its routes, the MODULATION page says (OFF)" + sz);
            dp.setBypass (false);
            dp.setTrigger (2);
            check (song.mixer.mods.mod[m].x.oneShot && song.mixer.mods.mod[m].p[3] > 0.5f, "the trigger: ONE-SHOT" + sz);
            if (auto* k = dp.keyNamed ("DRAWN")) k->triggerClick();
            pump (3);
            check (song.mixer.mods.mod[m].x.drawn && song.mixer.mods.mod[m].x.numPts >= 2 && dp.graph().editsPoints(), "DRAWN: its own wave, points to edit" + sz);
            {
                auto& gr = dp.graph();
                const int np = song.mixer.mods.mod[m].x.numPts;
                const int at = gr.addPoint (0.3f, 0.8f);
                gr.movePoint (at, 0.95f, 0.2f, false);   // (past its neighbour: kept before it)
                const auto& x = song.mixer.mods.mod[m].x;
                bool ordered = true; for (int i = 1; i < x.numPts; ++i) ordered &= x.pts[i].t >= x.pts[i - 1].t;
                check (at > 0 && x.numPts == np + 1 && ordered && x.pts[0].t == 0.0f && x.pts[x.numPts - 1].t == 1.0f, "a point added and dragged stays in order, the ends in place" + sz);
                gr.removePoint (at);
                check (song.mixer.mods.mod[m].x.numPts == np, "and removed" + sz);
            }
            // undo / redo: the panel follows
            const auto before = song.mixer.mods.mod[m];
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            check (! (song.mixer.mods.mod[m] == before), "undo takes the last edit back" + sz);
            r.proc->history.redo(); ed.refreshAll(); pump (2);
            check (song.mixer.mods.mod[m] == before, "redo returns it" + sz);
            // ENV 1: an ADSR whose graph is the engine's run, then an MSEG with points, a sustain point
            dp.selectTab (prv::DeviceTab::Env1); pump (2);
            check (dp.addModulator (targets[0]) && song.mixer.mods.mod[dp.modulator()].source == prv::ModSource::Env && dp.graph().mode() == prv::ui::ModGraph::Mode::Env
                   && dp.graph().noteOffAt() > 0.0f && dp.knobNames().contains ("SUSTAIN"), "ENV 1: an ADSR, its graph with the note let go" + sz);
            dp.setEnvType (true); pump (2);
            {
                const int e = dp.modulator();
                auto& gr = dp.graph();
                const int at = gr.addPoint (0.5f, 0.5f);
                gr.setSustain (at);
                check (song.mixer.mods.mod[e].source == prv::ModSource::Mseg && gr.mode() == prv::ui::ModGraph::Mode::Mseg && song.mixer.mods.mod[e].x.sustainPt == at,
                       "ENV 1 as an MSEG: a point added, SUSTAIN on it" + sz);
            }
            // STEP: 32 steps (v41), a step drawn
            dp.selectTab (prv::DeviceTab::Step); pump (2);
            check (dp.addModulator (targets.back()), "STEP: added" + sz);
            {
                const int sm = dp.modulator();
                dp.knobNamed ("STEPS")->onChange (1.0f); pump (2);
                dp.graph().setStep (31, 0.9f, false);
                check (prv::modStepCount (song.mixer.mods.mod[sm]) == 32 && std::abs (prv::modStepValue (song.mixer.mods.mod[sm], 31) - 0.9f) < 1e-6f, "32 steps, step 32 drawn" + sz);
            }
            // removing a modulator that also moves something else: only this effect's route goes
            dp.selectTab (prv::DeviceTab::Lfo1); pump (2);
            r.proc->withLock ([&] { song.mixer.mods.mod[m].route[5] = { prv::kModStripBase + 3, 0, -0.4f, 0.5f, "TRACK 4: VOLUME" }; });
            dp.removeModulator(); pump (2);
            check (song.mixer.mods.mod[m].on() && song.mixer.mods.mod[m].routes() == 1 && song.mixer.mods.mod[m].route[0].target == prv::kModStripBase + 3
                   && dp.statusText().contains ("KEPT"), "REMOVE: MOD " + juce::String (m + 1) + " kept for its other target, only this effect's route gone" + sz);
            // all 32 in use: refused with the reason, nothing taken over
            r.proc->withLock ([&] { for (int i = 0; i < prv::kMods; ++i) if (! song.mixer.mods.mod[i].on() && song.mixer.mods.mod[i].routes() == 0) prv::initModulator (song.mixer.mods.mod[i], prv::ModSource::Random); });
            dp.selectTab (prv::DeviceTab::Follower); pump (2);
            const auto all = song.mixer.mods;
            check (! dp.addModulator (targets[0]) && song.mixer.mods == all && dp.statusText().contains ("ALL 32"), "all 32 in use: ADD refused, the reason given, nothing changed" + sz);
            // fold
            dp.foldKey().triggerClick(); pump (2);
            check (dp.collapsed() && dp.preferredHeight() <= (int) (prv::ui::Theme::px * 16), "the section folds to its header" + sz);
            dp.foldKey().triggerClick(); pump (2);
            if (out != juce::File() && size.x == 1440)
            {
                dp.selectTab (prv::DeviceTab::Env1); pump (3);
                auto img = ed.createComponentSnapshot (ed.getLocalBounds());
                juce::FileOutputStream os (out.getChildFile ("tb14_device_mods_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os);
            }
            // a return's FILTER: no ENV tabs; a plug-in slot: no section
            const int rs = prv::returnSlot (0, 0);
            r.proc->withLock ([&] { prv::initFxSlot (song.mixer.slot (rs), prv::FxType::Filter); });
            r.proc->updateMixerEffects();
            ed.setView (PaulaProcessor::EditorState::View::Mixer); pump (3);
            mx.openEffect (rs); pump (5);
            check (dp.isVisible() && dp.tabs().size() == 4, "a send bus's FILTER: LFO 1 / 2, FOLLOWER, STEP (no ENV: no notes reach it)" + sz);
            // the GATE's steps: shown with the GATE on, click to open / shut (an undo step), copy and paste
            r.proc->withLock ([&] { auto& t = song.mixer.slot (slot); prv::initFxSlot (t, prv::FxType::Tremolo); t.p[prv::kGateMode] = 1.0f / 3.0f; song.mixer.gateOn = true; });
            r.proc->updateMixerEffects();
            st.instrument = 0; ed.refreshAll();
            ed.getInstruments().openEqFx(); pump (5);
            mx.openEffect (slot); pump (5);
            auto& ge = mx.gateStepEditor();
            if (std::getenv ("UI2_DEBUG")) std::printf ("DBG gate tab %d on %d showing %d visible %d dpvis %d parent %d steps %d/%d\n", (int) dp.gateTabShown(), (int) dp.onGateTab(), (int) ge.isShowing(), (int) ge.isVisible(), (int) dp.isVisible(), (int) (ge.getParentComponent() == &dp), ge.steps(), prv::gateStepCount (song.mixer.slot (slot).p));
            check (dp.gateTabShown() && dp.onGateTab() && ge.isVisible() && ge.getParentComponent() == &dp && ge.steps() == prv::gateStepCount (song.mixer.slot (slot).p),
                   "TREMOLO with its GATE: the section opens on its GATE STEPS tab, the step editor in it" + sz);
            {
                bool apart = true;
                const auto geInPage = mx.getLocalArea (&dp, ge.getBounds());
                for (int i = 0; i < prv::kFxParams; ++i) if (mx.param[i]->isVisible()) apart &= ! mx.param[i]->getBounds().intersects (geInPage);
                check (apart && dp.getLocalBounds().contains (ge.getBounds()), "the step editor overlaps no knob, inside the section" + sz);
            }
            dp.selectTab (prv::DeviceTab::Lfo1); pump (2);
            check (! ge.isVisible() && ! dp.onGateTab(), "another tab: the steps out of the way" + sz);
            dp.selectGateTab(); pump (2);
            const uint32_t p0 = prv::gatePattern (song.mixer.slot (slot).p);
            const auto u0 = r.proc->history.undoCount();
            ge.setStepOpen (1, ((p0 >> 1) & 1u) == 0, false);
            check (prv::gatePattern (song.mixer.slot (slot).p) == (p0 ^ 2u) && r.proc->history.undoCount() == u0 + 1, "a step clicked: the pattern changes, one undo step" + sz);
            ge.copy();
            ge.setPattern (0u, "GATE STEPS ALL SHUT");
            check (ge.paste() && prv::gatePattern (song.mixer.slot (slot).p) == (p0 ^ 2u), "COPY / PASTE" + sz);
            r.proc->history.undo(); r.proc->history.undo(); r.proc->history.undo(); ed.refreshAll(); pump (2);
            check (prv::gatePattern (song.mixer.slot (slot).p) == p0, "undo takes the steps back" + sz);
            check (! prv::fxParams (prv::FxType::Tremolo)[(size_t) prv::kGatePatA].target(), "the steps stay no automation or modulation target" + sz);
            if (out != juce::File() && size.x == 1440)
            {
                auto img = ed.createComponentSnapshot (ed.getLocalBounds());
                juce::FileOutputStream os (out.getChildFile ("tb14_gate_steps_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os);
            }
        }
        }
        // ---- the V4 default (M-5): FILTER's page carries no TB6 section - its dock and right-click MAP take its place; a TREMOLO's GATE keeps its
        //      steps alone (no LFO / ENV tab beside them); and every modulator that section showed is still reached and edited on the MODULATION page
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& mx = ed.getMixer(); auto& song = r.proc->song;
            const int slot = prv::instrumentSlot (0, 0);
            // a song from before V4: MOD 1 an LFO on this FILTER's CUTOFF, as the TB6 section's LFO 1 made it
            r.proc->withLock ([&] {
                prv::initFxSlot (song.mixer.slot (slot), prv::FxType::Filter);
                prv::initModulator (song.mixer.mods.mod[0], prv::ModSource::Lfo);
                song.mixer.mods.mod[0].route[0] = { slot, 1, 0.5f, 0.5f, "INSTRUMENT 01 FILTER: CUTOFF" };
            });
            r.proc->updateMixerEffects();
            st.instrument = 0; ed.refreshAll();
            ed.getInstruments().openEqFx(); pump (5);
            mx.openEffect (slot); pump (5);
            auto& dp = mx.deviceModPanel();
            const bool folded = ! dp.isVisible() && dp.tabs().empty() && ed.bankDock.isVisible() && ed.bankDock.bank() == 0;
            snapTo (ed, out, "m5_filter_page_v4_1440.png");
            // the right-click: the song's modulators still offered (MOD 1 moves CUTOFF; on RESO it MOVES IT TOO), no A NEW ... MOVES IT (the TB6
            // section's), and EDIT MOD 1 takes you to the MODULATION page with MOD 1 picked
            juce::StringArray onCutoff, onReso;
            for (const auto& it : mx.modulationItems (slot, 1)) onCutoff.add (it.name);
            for (const auto& it : mx.modulationItems (slot, 2)) onReso.add (it.name);
            bool noNew = true; for (const auto& s : onCutoff) noNew = noNew && ! s.startsWith ("A NEW "); for (const auto& s : onReso) noNew = noNew && ! s.startsWith ("A NEW ");
            const bool songMods = onCutoff.contains ("MOD 1 (LFO) STOPS MOVING IT") && onReso.contains ("MOD 1 (LFO) MOVES IT TOO");
            bool toPage = false;
            for (const auto& it : mx.modulationItems (slot, 1)) if (it.name.startsWith ("EDIT MOD 1")) { it.action(); settle(); toPage = mx.page() == prv::ui::MixerPage::Page::Mods && mx.modPageView().selected() == 0; break; }
            check (noNew && songMods && toPage, "M-5: a FILTER knob's right-click - no A NEW ... MOVES IT " + juce::String (noNew ? "yes" : "NO") + "; the song's MOD 1 offered (STOPS MOVING IT on CUTOFF, MOVES IT TOO on RESO) "
                   + (songMods ? "yes" : "NO") + "; EDIT MOD 1: the MODULATION page, MOD 1 picked " + (toPage ? "yes" : "NO") + " - " + onCutoff.joinIntoString (" / "));
            ed.getInstruments().openEqFx(); pump (5); mx.openEffect (slot); pump (5);
            // the GATE: its steps alone
            r.proc->withLock ([&] { auto& t = song.mixer.slot (prv::instrumentSlot (0, 1)); prv::initFxSlot (t, prv::FxType::Tremolo); t.p[prv::kGateMode] = 1.0f / 3.0f; song.mixer.gateOn = true; });
            r.proc->updateMixerEffects(); ed.refreshAll();
            mx.openEffect (prv::instrumentSlot (0, 1)); pump (5);
            auto& ge = mx.gateStepEditor();
            const bool gateAlone = dp.isVisible() && dp.gateTabShown() && dp.onGateTab() && dp.tabs().empty() && ge.isVisible() && ge.getParentComponent() == &dp
                                   && ge.steps() == prv::gateStepCount (song.mixer.slot (prv::instrumentSlot (0, 1)).p) && mx.getBounds().getBottom() <= ed.bankDock.getY();
            const uint32_t p0 = prv::gatePattern (song.mixer.slot (prv::instrumentSlot (0, 1)).p);
            const auto u0 = r.proc->history.undoCount();
            ge.setStepOpen (1, ((p0 >> 1) & 1u) == 0, false);
            const bool stepWorks = prv::gatePattern (song.mixer.slot (prv::instrumentSlot (0, 1)).p) == (p0 ^ 2u) && r.proc->history.undoCount() == u0 + 1;
            snapTo (ed, out, "m5_gate_steps_v4_1440.png");
            check (folded && gateAlone && stepWorks, "M-5: FILTER's page - no TB6 section, the dock instead " + juce::String (folded ? "yes" : "NO") + "; a TREMOLO's GATE: its steps alone, no LFO / ENV tab, above the dock "
                   + (gateAlone ? "yes" : "NO") + "; a step clicked, one undo step " + (stepWorks ? "yes" : "NO"));
            // SONG MODULATORS: the MODULATION page lists MOD 1 with its route on CUTOFF and edits it - a second target added, BYPASS, its source -
            // each an undo step, the route from before kept
            ed.setView (PaulaProcessor::EditorState::View::Mixer); mx.showMods(); mx.refresh(); pump (5);
            auto& mp = mx.modPageView();
            mp.select (0); mp.refresh(); pump (3);
            const bool listed = mp.isVisible() && mp.selected() == 0 && mp.modButtonText (0).contains ("LFO") && mp.routeText (0).contains ("CUTOFF");
            const int u1 = r.proc->history.undoCount();
            mp.addRoute ({ slot, 2, 0.25f, 0.5f, "INSTRUMENT 01 FILTER: RESO" }); settle();
            mp.setBypass (true); settle();
            const bool bypassed = song.mixer.mods.mod[0].x.bypass;
            mp.setBypass (false); settle();
            mp.setSource (prv::ModSource::Env); settle();
            const auto& m0 = song.mixer.mods.mod[0];
            const bool edited = m0.routes() == 2 && m0.route[0].target == slot && m0.route[0].param == 1 && m0.route[1].param == 2 && bypassed && ! m0.x.bypass
                                && m0.source == prv::ModSource::Env && r.proc->history.undoCount() >= u1 + 4;
            snapTo (ed, out, "m5_song_modulators_1440.png");
            check (listed && edited, "M-5: SONG MODULATORS - the MODULATION page lists the song's MOD 1 (LFO) with its route on the FILTER's CUTOFF " + juce::String (listed ? "yes" : "NO")
                   + "; edited there - a target added, BYPASS on / off, its source changed, the old route kept, each an undo step " + (edited ? "yes" : "NO"));
            // ALL SETTINGS: the settings the MODULATION page doesn't carry - the FILTER's page opens with the TB6 section showing MOD 1, in the
            // dock's place; an ENV made an MSEG there (an undo step); another page and back: the section folded, the dock again
            mp.refresh(); pump (2);
            const bool keyShownNow = mp.allSettingsBtn.isVisible();
            st.instrument = 0; ed.refreshAll(); ed.getInstruments().openEqFx(); pump (5);   // (from the instrument's own pages, as the inset)
            ed.setView (PaulaProcessor::EditorState::View::Mixer); mx.showMods (0); mx.refresh(); pump (3);
            mp.allSettingsBtn.triggerClick(); settle(); ed.resized(); pump (5);
            const bool opened = mx.songModulatorSectionOpen() && dp.isVisible() && dp.modulator() == 0 && mx.effectSlot() == slot && ! ed.bankDock.isVisible();
            snapTo (ed, out, "m5_all_settings_1440.png");
            const int u2 = r.proc->history.undoCount();
            dp.setEnvType (true); settle();
            const bool tb6Edit = song.mixer.mods.mod[0].source == prv::ModSource::Mseg && r.proc->history.undoCount() == u2 + 1;
            mx.openEffect (prv::instrumentSlot (0, 1)); mx.refresh(); pump (3);
            mx.openEffect (slot); mx.refresh(); ed.resized(); pump (5);
            const bool foldedAgain = ! mx.songModulatorSectionOpen() && ! dp.isVisible();
            check (keyShownNow && opened && tb6Edit && foldedAgain, "M-5: SONG MODULATORS' ALL SETTINGS shown for MOD 1 " + juce::String (keyShownNow ? "yes" : "NO") + "; the FILTER's page with the TB6 section on MOD 1, in the dock's place "
                   + (opened ? "yes" : "NO") + "; its ENV made an MSEG there, one undo step " + (tb6Edit ? "yes" : "NO") + "; another effect and back: folded again " + (foldedAgain ? "yes" : "NO"));
        }
    }

    static void wp7Fx (const juce::File& out)
    {
        line ("TB15. THE EFFECTS' NEW CONTROLS AND THE GAIN REDUCTION METER (Test Build 6, WP7; POLAR)");
        for (auto size : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 1280, 800 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& mx = ed.getMixer(); auto& song = r.proc->song;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            const int slot = prv::trackSlot (0, 0);
            auto open = [&] (prv::FxType t, std::function<void (prv::FxSlot&)> set = {})
            {
                r.proc->withLock ([&] { prv::initFxSlot (song.mixer.slot (slot), t); if (set) set (song.mixer.slot (slot)); });
                r.proc->updateMixerEffects();
                ed.refreshAll();
                ed.setView (PaulaProcessor::EditorState::View::Mixer); pump (3);
                mx.openEffect (slot); pump (5);
            };
            // COMPRESSOR: DETECT, KNEE, SC FILTER as knobs of the one size, and the meter in the module after them
            open (prv::FxType::Compressor);
            bool sameDial = true, shown = true;
            for (int i = 0; i < 9; ++i) { shown &= mx.param[i]->isVisible(); sameDial &= mx.param[i]->rotary && mx.param[i]->dialPx == mx.param[0]->dialPx; }
            check (shown && sameDial && mx.param[6]->getLabel() == "DETECT" && mx.param[7]->getLabel() == "KNEE" && mx.param[8]->getLabel() == "SC FILTER",
                   "COMPRESSOR: DETECT, KNEE, SC FILTER as knobs the size of the others" + sz);
            check (mx.param[6]->format (0.0f) == "PEAK" && mx.param[7]->format (0.0f) == "HARD" && mx.param[8]->format (0.0f) == "OFF",
                   "their first values: PEAK, HARD, OFF (the COMPRESSOR as before)" + sz);
            const auto gr = mx.grMeterBounds();
            bool apart = true;
            for (int i = 0; i < prv::kFxParams; ++i) if (mx.param[i]->isVisible()) apart &= ! mx.param[i]->getBounds().intersects (gr);
            check (! gr.isEmpty() && apart && mx.getLocalBounds().contains (gr) && ! gr.intersects (mx.deviceModPanel().getBounds()),
                   "the GAIN RED meter: a cell of its own after the knobs, inside the page, clear of the modulation section" + sz);
            r.proc->player.mixer().uiFxGr[slot].store (-9.0f); mx.tick();
            const float lit = mx.grShownForTest();
            for (int i = 0; i < 60; ++i) mx.tick();
            check (std::abs (lit + 9.0f) < 0.01f && mx.grShownForTest() == 0.0f, "it shows the reduction the audio left (-9 DB) and falls back to 0 when there is none" + sz);
            // any other effect: no meter
            open (prv::FxType::Filter);
            check (mx.grMeterBounds().isEmpty(), "no meter on another effect (FILTER)" + sz);
            // CHORUS / FLANGER / PHASER: SYNC as a key; on, the RATE reads as a note length
            struct Sy { prv::FxType t; int rate, sync; };
            for (const auto& c : { Sy { prv::FxType::Chorus, 0, 5 }, Sy { prv::FxType::Flanger, 0, 7 }, Sy { prv::FxType::Phaser, 1, 7 } })
            {
                open (c.t, [&] (prv::FxSlot& sl) { sl.p[c.sync] = 1.0f; });
                const auto txt = mx.paramToggle[c.sync]->getButtonText();
                const auto rateText = mx.param[c.rate]->format (0.4f);
                check (mx.paramToggle[c.sync]->isVisible() && txt.contains ("SYNC") && txt.contains ("ON") && rateText.contains ("/") && ! rateText.contains ("HZ"),
                       juce::String (prv::fxName (c.t)) + ": SYNC a key (" + txt + "); on, RATE reads " + rateText + sz);
                bool apartK = true;
                for (int i = 0; i < prv::kFxParams; ++i) if (i != c.sync && mx.param[i]->isVisible()) apartK &= ! mx.param[i]->getBounds().intersects (mx.paramToggle[c.sync]->getBounds());
                check (apartK, "  overlapping none of its knobs" + sz);
            }
            // FREQ SHIFTER: CARRIER a knob with SINE / TRIANGLE / SQUARE
            open (prv::FxType::FreqShift, [] (prv::FxSlot& sl) { sl.p[0] = 1.0f; sl.p[6] = 1.0f; });
            check (mx.param[6]->isVisible() && mx.param[6]->getLabel() == "CARRIER" && mx.param[6]->format (0.0f) == "SINE" && mx.param[6]->format (0.5f) == "TRIANGLE"
                   && mx.param[6]->format (1.0f) == "SQUARE", "FREQ SHIFTER: CARRIER a knob - SINE, TRIANGLE, SQUARE" + sz);
            if (out != juce::File() && size.x == 1440)
            {
                open (prv::FxType::Compressor, [] (prv::FxSlot& sl) { sl.p[6] = 1.0f; sl.p[7] = 0.5f; });
                r.proc->player.mixer().uiFxGr[slot].store (-9.0f); mx.tick(); pump (3);
                auto img = ed.createComponentSnapshot (ed.getLocalBounds());
                juce::FileOutputStream os (out.getChildFile ("tb15_compressor_gain_reduction_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os);
            }
        }
    }

    static void presetBrowsers (const juce::File& out)
    {
        line ("TB16. THE PRESET BROWSERS (Test Build 6, WP9-WP11): TABLE and FX - search, categories, MINE, safe loading, AUDITION");
        for (auto size : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 1280, 800 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            // ---- TABLE
            st.instrument = 0; ed.refreshAll();
            ed.setView (PaulaProcessor::EditorState::View::Table); pump (5);
            auto& tp = ed.getTablePage();
            if (tp.bankView()) tp.setBankView (false);
            juce::String said; auto wasStatus = tp.onStatus; tp.onStatus = [&] (const juce::String& m) { said = m; };
            tp.presetBtn.triggerClick(); settle();
            auto* b = tp.presetBrowser();
            check (b != nullptr && tp.presetsShowing() && tp.getLocalBounds().contains (b->getBounds()), "PRESETS... opens the TABLE browser over the page" + sz);
            if (b == nullptr) { tp.onStatus = wasStatus; continue; }
            int mine0 = 0; for (int i = 0; i < b->shownCount(); ++i) mine0 += b->shownItem (i)->mine;
            check (b->shownCount() - mine0 == 512 && b->categoryRows().size() == (int) prv::tableFactoryCategories().size() + 2, "all 512 factory tables listed, 18 categories with ALL and MINE" + sz);
            b->setQuery ("amen");
            bool allAmen = b->shownCount() >= 40;
            for (int i = 0; i < b->shownCount(); ++i)
            {
                const auto* it = b->shownItem (i);
                allAmen &= (it->name + it->description + it->category + it->suits).toUpperCase().contains ("AMEN");
            }
            check (allAmen, "typing AMEN finds the Amen edits (" + juce::String (b->shownCount()) + "), every one mentions it" + sz);
            b->setQuery ({}); b->setCategory ("APACHE EDITS");
            check (b->shownCount() == 24 && b->shownItem (0)->category == "APACHE EDITS", "the APACHE EDITS category: its 24" + sz);
            b->setCategory ("ALL"); b->setQuery ("glide");
            check (b->shownCount() > 0, "GLIDE finds tables by what they do (" + juce::String (b->shownCount()) + ")" + sz);
            // load one into the instrument's table: an independent copy, one undo step
            b->setQuery ("808 zap"); b->selectRow (0);
            const auto undo0 = r.proc->history.undoCount();
            const int selIndex = b->selectedItem()->index;   // (read before LOAD: the page refills the browser's list - ASan, TB6 WP15)
            b->loadSelected(); settle();
            const auto& want = prv::tableFactoryPresets()[(size_t) selIndex].table;
            check (song.instruments[0].table == want && r.proc->history.undoCount() == undo0 + 1, "LOAD copies it into instrument 01's TABLE (ON), one undo step" + sz);
            song.instruments[0].table.rows[0].note = 5;   // (the copy is the song's: the library is untouched)
            check (prv::tableFactoryPresets()[(size_t) selIndex].table.rows[0].note == 12, "editing the copy leaves the library as it was" + sz);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            // a table with NEW TABLE COMMANDS in a song with the switch off says so
            {
                r.proc->withLock ([&] { song.tableCommands2 = false; });
                b->setQuery ("bend in from octave"); b->selectRow (0); b->loadSelected(); settle();
                check (said.contains ("NEW TABLE COMMANDS") && song.tableCommands2 == false, "a NEW TABLE COMMANDS table in a song with them off: loaded, and it says so; the switch untouched" + sz);
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                r.proc->withLock ([&] { song.tableCommands2 = true; });
            }
            // MINE: save, list, delete
            tp.saveMyTablePreset ("UI2 TEST TABLE"); settle();
            b->setQuery ({}); b->setCategory ("MINE");
            bool found = false; for (int i = 0; i < b->shownCount(); ++i) found |= b->shownItem (i)->name == "UI2 TEST TABLE" && b->shownItem (i)->mine;
            check (found, "SAVE AS MINE: it is listed under MINE" + sz);
            for (int i = 0; i < b->shownCount(); ++i) if (b->shownItem (i)->name == "UI2 TEST TABLE") { b->selectRow (i); break; }
            if (b->selectedItem() != nullptr && b->onDelete) { const auto item = *b->selectedItem(); b->onDelete (item); }
            b->setCategory ("MINE");
            found = false; for (int i = 0; i < b->shownCount(); ++i) found |= b->shownItem (i)->name == "UI2 TEST TABLE";
            check (! found, "DELETE MINE removes it" + sz);
            b->setCategory ("ALL");
            if (out != juce::File() && size.x == 1440)
            {
                b->setQuery ("amen"); b->selectRow (3); pump (3);
                auto img = ed.createComponentSnapshot (ed.getLocalBounds());
                juce::FileOutputStream os (out.getChildFile ("tb16_table_preset_browser_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os);
                b->setQuery ({});
            }
            // the bank: an empty slot takes the preset and its name and category; a slot holding rows asks first
            tp.setBankView (true); pump (3);
            const int s0 = prv::firstFreeBankSlot (song);
            tp.selectBankSlot (s0); pump (2);
            const auto& amen = prv::tableFactoryPresets()[0];
            tp.applyTablePreset (amen.table, amen.name, amen.category, amen.usesNewCommands()); settle();
            auto amenOff = amen.table; amenOff.on = false;   // (a bank table's ON is never used: kept off)
            check (song.tableBank[(size_t) s0].table == amenOff && juce::String (song.tableBank[(size_t) s0].name) == juce::String (amen.name).substring (0, prv::kBankNameMax)
                   && juce::String (song.tableBank[(size_t) s0].category) == juce::String (amen.category), "an empty bank slot takes the table, its name and category" + sz);
            const auto heldBefore = song.tableBank[(size_t) s0];
            const auto& other = prv::tableFactoryPresets()[100];
            tp.requestTablePreset (other.table, other.name, other.category, other.usesNewCommands()); pump (5);
            check (song.tableBank[(size_t) s0] == heldBefore && juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0, "a bank slot holding rows is never replaced silently: REPLACE is asked first" + sz);
            while (auto* mc = juce::ModalComponentManager::getInstance()->getModalComponent (0)) { mc->exitModalState (0); pump (3); if (juce::ModalComponentManager::getInstance()->getNumModalComponents() == 0) break; }
            pump (5);
            check (song.tableBank[(size_t) s0] == heldBefore, "CANCEL keeps it as it was" + sz);
            tp.showPresets (false); tp.onStatus = wasStatus;
            tp.setBankView (false);
            // ---- FX
            const int slot = prv::trackSlot (0, 0);
            r.proc->withLock ([&] { prv::initFxSlot (song.mixer.slot (slot), prv::FxType::Filter); });
            r.proc->updateMixerEffects();
            ed.refreshAll();
            ed.setView (PaulaProcessor::EditorState::View::Mixer); settle();
            auto& mx = ed.getMixer();
            mx.openEffect (slot); settle();
            check (mx.getWidth() > 0 && mx.getHeight() > 0, "NEW-047: the MIXER opened from the TABLE page is laid out (" + mx.getLocalBounds().toString() + ")" + sz);
            mx.presetBtn.triggerClick(); settle();
            auto* fb = mx.fxPresetBrowser();
            check (fb != nullptr && mx.fxPresetsShowing() && mx.getLocalBounds().contains (fb->getBounds()), "PRESETS... opens the FX browser over the effect page" + sz);
            if (fb != nullptr && ! (mx.fxPresetsShowing() && mx.getLocalBounds().contains (fb->getBounds())))
                line ("    (showing " + juce::String ((int) mx.fxPresetsShowing()) + ", page " + mx.getLocalBounds().toString() + ", browser " + fb->getBounds().toString() + ")");
            if (fb == nullptr) continue;
            int filters = 0; for (const auto& pr : prv::fxLibrary()) filters += pr.type == prv::FxType::Filter;
            int shownFactory = 0; bool onlyFilter = true;
            for (int i = 0; i < fb->shownCount(); ++i) { const auto* it = fb->shownItem (i); if (! it->mine) { ++shownFactory; onlyFilter &= it->group == "FILTER"; } }
            check (shownFactory == filters && onlyFilter, "the slot's effect's presets first: FILTER's " + juce::String (filters) + sz);
            fb->setAllGroups (true);
            shownFactory = 0; for (int i = 0; i < fb->shownCount(); ++i) shownFactory += ! fb->shownItem (i)->mine;
            check (shownFactory == 512, "ALL EFFECTS: all 512" + sz);
            // AUDITION: in place, no undo step, no modulators; CLOSE puts the slot back exactly
            const auto slotBefore = song.mixer.slot (slot);
            const auto modsBefore = song.mixer.mods;
            const auto undoA = r.proc->history.undoCount();
            fb->setQuery ("dark dnb void"); fb->selectRow (0);
            fb->auditionSelected(); settle();
            check (song.mixer.slot (slot).type == prv::FxType::Vast && r.proc->history.undoCount() == undoA && song.mixer.mods == modsBefore && mx.auditioning(),
                   "AUDITION sets the VAST preset in place: no undo step, no modulators" + sz);
            mx.showFxPresets (false); settle();
            check (song.mixer.slot (slot).type == slotBefore.type && std::equal (slotBefore.p, slotBefore.p + prv::kFxParams, song.mixer.slot (slot).p) && ! mx.auditioning(),
                   "CLOSE puts the slot back as it was" + sz);
            // LOAD with modulation: free modulators only, one undo step
            mx.showFxPresets (true); settle();
            fb->setAllGroups (true); fb->setQuery ("lp wobble 1/4"); fb->selectRow (0);
            const int lib = fb->selectedItem()->index;
            const auto undoL = r.proc->history.undoCount();
            fb->loadSelected(); settle();
            const auto& pr = prv::fxLibrary()[(size_t) lib];
            int moving = 0; for (const auto& m : song.mixer.mods.mod) for (const auto& rt : m.route) moving += rt.valid() && rt.target == slot;
            check (song.mixer.slot (slot).type == pr.type && moving == (int) pr.mods[0].routes.size() && r.proc->history.undoCount() == undoL + 1 && ! mx.fxPresetsShowing(),
                   "LOAD: LP WOBBLE 1/4 with its LFO in a free modulator, one undo step, the browser closes" + sz);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            int left = 0; for (const auto& m : song.mixer.mods.mod) for (const auto& rt : m.route) left += rt.valid() && rt.target == slot;
            check (left == 0, "undo takes the preset and its modulator back" + sz);
            // all 32 in use: the controls load, the movement is refused and said, every modulator kept
            r.proc->withLock ([&] { for (int m = 0; m < prv::kMods; ++m) { prv::initModulator (song.mixer.mods.mod[(size_t) m], prv::ModSource::Lfo); song.mixer.mods.mod[(size_t) m].route[0] = { prv::trackSlot (2, 0), 0, 0.2f, 0.5f, "X" }; } });
            const auto fullMods = song.mixer.mods;
            juce::String fsaid; auto wasFx = mx.onStatus; mx.onStatus = [&] (const juce::String& m) { fsaid = m; };
            mx.loadLibraryPreset (lib); settle();
            mx.onStatus = wasFx;
            check (song.mixer.mods == fullMods && song.mixer.slot (slot).type == pr.type && fsaid.contains ("WITHOUT THE MOVEMENT"), "all 32 modulators in use: the settings load, the movement is refused and said, every modulator kept" + sz);
            if (out != juce::File() && size.x == 1440)
            {
                mx.showFxPresets (true); settle();
                auto* fb2 = mx.fxPresetBrowser();
                fb2->setQuery ({}); fb2->setAllGroups (true); fb2->setCategory ("DARK DNB"); fb2->selectRow (2); pump (3);
                auto img = ed.createComponentSnapshot (ed.getLocalBounds());
                juce::FileOutputStream os (out.getChildFile ("tb16_fx_preset_browser_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os);
                mx.showFxPresets (false);
            }
        }
    }

    static void tableBank (const juce::File& out)
    {
        line ("TB. TABLE BANK AND TABLE HELP (PG-023, PF-027, issue #7): views, bank editing, undo, files, audition, keys, help");
        using V = PaulaProcessor::EditorState::View;
        for (auto size : { juce::Point<int> { 1024, 700 }, juce::Point<int> { 1440, 940 }, juce::Point<int> { 2560, 1440 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& tp = ed.tablePage;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            st.instrument = 0; ed.refreshAll();
            ed.tableNavBtn.onClick(); pump (5);
            check (st.view == V::Table && ! tp.bankView() && tp.isVisible(), "TABLE opens on INSTRUMENT TABLE" + sz);
            // every button of both views inside the page and overlapping no other
            auto layoutOk = [&] (const juce::String& what)
            {
                std::vector<juce::Component*> shown;
                for (auto* c : tp.getChildren()) if (c->isVisible() && c != tp.helpPanel()) shown.push_back (c);
                bool inside = true, apart = true;
                for (size_t i = 0; i < shown.size(); ++i)
                {
                    inside = inside && tp.getLocalBounds().contains (shown[i]->getBounds()) && shown[i]->getWidth() > 0;
                    for (size_t j = i + 1; j < shown.size(); ++j) apart = apart && ! shown[i]->getBounds().intersects (shown[j]->getBounds());
                }
                check (inside && apart && tp.cellRect (15, 3).getBottom() <= (float) tp.getHeight(), what + ": every control inside the page, none overlapping, all 16 rows shown" + sz);
            };
            layoutOk ("INSTRUMENT TABLE");
            // the views: switching changes nothing in the song, no TABLE ON, nothing playing
            song.instruments[0].table.on = true; song.instruments[0].table.rows[0].note = 3;
            const auto instBefore = song.instruments[0].table;
            const auto undoBefore = r.proc->history.undoCount();
            // (the song started without the PLAY key, which goes to the pattern by design: the page stays open)
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); }); r.play (4);
            const bool playing = r.proc->player.isPlaying();
            tp.setBankView (true); pump (3); r.play (2);
            check (playing && tp.bankView() && st.tableBankView && st.view == V::Table && song.instruments[0].table == instBefore && r.proc->history.undoCount() == undoBefore && r.proc->player.isPlaying(),
                   "TABLE BANK: the view changes; the instrument's table, its ON, the history and playback as they were" + sz);
            layoutOk ("TABLE BANK");
            r.proc->withLock ([&] { r.proc->player.stop(); }); r.play (2);
            if (size.x == 1440 && out != juce::File())
            {
                auto shot = [&] (const juce::String& name) { auto img = tp.createComponentSnapshot (tp.getLocalBounds()); juce::FileOutputStream os (out.getChildFile (name)); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os); };
                song.tableBank[0].name = "Flam Roll"; song.tableBank[0].category = "DRUMS"; song.tableBank[0].table.rows[0].vol = 0x18; song.tableBank[0].table.rows[1].cmd = 0xE; song.tableBank[0].table.rows[1].param = 0x90;
                song.tableBank[3].name = "Minor Arp"; song.tableBank[3].category = "ARPS"; song.tableBank[3].table.rows[1].note = 3; song.tableBank[3].table.rows[2].note = 7;
                tp.refilter(); tp.selectBankSlot (0); tp.repaint(); pump (3);
                shot ("tb4_table_bank_polar.png");
                tp.setBankView (false); pump (3); shot ("tb4_table_instrument_polar.png");
                tp.showHelp (true); pump (3); shot ("tb4_table_help_polar.png"); tp.showHelp (false);
                tp.setBankView (true); pump (3);
                for (auto& b : song.tableBank) b = prv::BankTable {};
                tp.refilter();
            }
            // ADD, edit, CLONE, RENAME, CATEGORY, DELETE - each an undo step; slot numbers never move
            const int a = tp.addBankTable();
            check (a == 0 && song.tableBank[0].present() && song.tableBank[0].name == "TABLE 01" && tp.bankSlot() == 0 && ! tp.listFocus, "ADD: slot 01, named TABLE 01, picked, the editor has the keys" + sz);
            tp.setNote (1, 7); tp.setFx (2, 0, 0xE, 0x90);
            check (song.tableBank[0].table.rows[1].note == 7 && song.tableBank[0].table.rows[2].cmd == 0xE && ! song.tableBank[0].table.on && song.instruments[0].table == instBefore,
                   "typing into the bank's editor writes bank table 01 only (no ON; the instrument's table untouched)" + sz);
            // (NEW-033) -12 typed over a NOTE that holds +05 gives -12 (it gave +12); -7 into an empty cell as before
            tp.setNote (3, 5); tp.row = 3; tp.col = 0; tp.digit = 0; tp.negPending = false;
            for (auto ch : { '-', '1', '2' }) tp.typeKey (ch);
            const int over = song.tableBank[0].table.rows[3].note;
            tp.setNote (4, prv::kTableNoNote); tp.row = 4; tp.col = 0; tp.digit = 0; tp.negPending = false;
            for (auto ch : { '-', '7' }) tp.typeKey (ch);
            check (over == -12 && song.tableBank[0].table.rows[4].note == -7, "NEW-033: -12 typed over +05 is -12; -7 into an empty NOTE is -7" + sz);
            tp.setNote (3, prv::kTableNoNote); tp.setNote (4, prv::kTableNoNote);
            // (NEW-035) the cell help gives the TABLE meaning: E93 once on its row, E40 not used in a table
            tp.setFx (5, 0, 0xE, 0x93); tp.row = 5; tp.col = 2;
            const auto e9 = tp.helpFor();
            // (Test Build 6, D1: E40 runs in a table with NEW TABLE COMMANDS on - a new song's - so E50, which no table runs, is the
            // "not used" case now; E40 is checked both ways)
            tp.setFx (5, 0, 0xE, 0x50);
            const auto e5 = tp.helpFor();
            const bool was2 = song.tableCommands2;
            song.tableCommands2 = false; tp.setFx (5, 0, 0xE, 0x40);
            const auto e4off = tp.helpFor();
            song.tableCommands2 = true; tp.setFx (5, 0, 0xE, 0x41);
            const auto e4on = tp.helpFor();
            song.tableCommands2 = was2;
            tp.setFx (5, 0, 0, 0);
            check (e9.contains ("ONCE, ON THIS ROW") && ! e9.contains ("EVERY") && e5.contains ("NOT USED IN A TABLE"), "NEW-035: the cell help gives the TABLE meaning (E93 once; E50 not used in a table)" + sz);
            check (e4off.contains ("NEW TABLE COMMANDS IS OFF") && e4on.contains ("VIBRATO WAVEFORM 1") && ! e4on.contains ("NOT USED"),
                   "Test Build 6, D1: E41 in the cell help - not used while the song's NEW TABLE COMMANDS is off, the vibrato's wave when on" + sz);
            const int c = tp.cloneBankTable();
            check (c == 1 && song.tableBank[1].table == song.tableBank[0].table && song.tableBank[1].name == "TABLE 01 2" && tp.bankSlot() == 1, "CLONE: a copy in slot 02" + sz);
            tp.selectBankSlot (0); tp.renameBankTable ("flam roll"); tp.setBankCategory ("drums");
            check (song.tableBank[0].name == "Flam Roll" && song.tableBank[0].category == "DRUMS" && tp.bankCategories().contains ("DRUMS"), "RENAME (capitals as names get them) and CATEGORY" + sz);
            tp.setSearch ("flam"); const auto found = tp.listedSlots();
            tp.setSearch ("02"); const bool byNumber = std::find (tp.listedSlots().begin(), tp.listedSlots().end(), 1) != tp.listedSlots().end();
            tp.setSearch ({}); tp.setCategoryFilter ("DRUMS"); const auto drums = tp.listedSlots(); tp.setCategoryFilter ({});
            check (found == std::vector<int> { 0 } && byNumber && drums == std::vector<int> { 0 } && tp.listedSlots().size() == 2, "SEARCH by name and number, SHOW by category" + sz);
            tp.selectBankSlot (1);
            const auto before = r.proc->history.undoCount();
            check (tp.deleteBankTable() && ! song.tableBank[1].present() && song.tableBank[0].present(), "DELETE empties slot 02 only (01 keeps its number)" + sz);
            r.proc->history.undo();
            check (song.tableBank[1].present() && song.tableBank[1].name == "TABLE 01 2" && r.proc->history.undoCount() == before, "UNDO brings slot 02 back" + sz);
            r.proc->history.redo();
            check (! song.tableBank[1].present(), "REDO deletes it again" + sz);
            // bank <-> instrument: TO INSTRUMENT keeps its ON; TO BANK names the slot after it; COPY / PASTE across the views
            st.instrument = 0; tp.selectBankSlot (0);
            tp.copyBankToInstrument();
            check (song.instruments[0].table.rows[1].note == 7 && song.instruments[0].table.on, "TO INSTRUMENT: the bank table's rows in instrument 01's table, its ON as it was" + sz);
            song.instruments[0].table.on = false;
            tp.setBankView (false); tp.setNote (0, 12);
            const int tb = tp.copyInstrumentToBank();
            check (tb == 1 && song.tableBank[1].table.rows[0].note == 12 && ! song.tableBank[1].table.on && ! song.instruments[0].table.on, "TO BANK: the first empty slot (02), the instrument's ON untouched" + sz);
            // (NEW-042: each click handled before the next step - Test Build 5's native failure at 2560 x 1440 is put down, by reading, to
            // waiting only 1 ms for it)
            tp.setBankView (true); tp.selectBankSlot (0); tp.copyBtn.triggerClick(); const bool copied = settle();
            tp.setBankView (false); st.instrument = 2; song.instruments[2].table.on = true; tp.pasteBtn.triggerClick(); const bool pasted = settle();
            check (copied && pasted && song.instruments[2].table.rows[1].note == 7 && song.instruments[2].table.on, "COPY a bank table, PASTE into instrument 03: rows in, its ON kept" + sz);
            st.instrument = 0;
            // files: a table and the whole bank out and back in
            auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_tb4_bank");
            dir.deleteRecursively(); dir.createDirectory();
            tp.setBankView (true); tp.selectBankSlot (0);
            const auto keep0 = song.tableBank[0], keep1 = song.tableBank[1];
            check (tp.exportBankTable (dir.getChildFile ("one.ttable")) && tp.exportWholeBank (dir.getChildFile ("all.ttbank")), "EXPORT a table and the bank" + sz);
            tp.selectBankSlot (9); juce::String err;
            check (tp.importBankTable (dir.getChildFile ("one.ttable"), err) && song.tableBank[9].table == keep0.table && song.tableBank[9].name == keep0.name, "IMPORT a table into slot 0A" + sz);
            for (auto& b : song.tableBank) b = prv::BankTable {};
            song.tableBank[0].name = "MINE";
            check (tp.importWholeBank (dir.getChildFile ("all.ttbank"), false, err) && song.tableBank[0].name == "MINE" && song.tableBank[1] == keep1
                   && song.tableBank[2].table == keep0.table, "IMPORT BANK - ADD: mine kept, 02 in its own number, 01 (taken) into the first free slot" + sz);
            const auto undoImport = r.proc->history.undoCount();
            check (tp.importWholeBank (dir.getChildFile ("all.ttbank"), true, err) && song.tableBank[0] == keep0 && song.tableBank[1] == keep1 && ! song.tableBank[2].present()
                   && r.proc->history.undoCount() == undoImport + 1, "IMPORT BANK - REPLACE: the file's bank, each in its own number, one undo step" + sz);
            r.proc->history.undo();
            check (song.tableBank[0].name == "MINE" && song.tableBank[2].present(), "UNDO puts the bank back as it was" + sz);
            check (! tp.importWholeBank (dir.getChildFile ("missing.ttbank"), true, err) && err.isNotEmpty(), "a file that isn't there: refused with a message" + sz);
            dir.deleteRecursively();
            // the audition: HOLD TO PLAY in the bank plays its table with the instrument at the top; nothing written
            tp.selectBankSlot (1);
            const auto bankNowHeld = std::make_unique<decltype (song.tableBank)> (song.tableBank); const auto& bankNow = *bankNowHeld;   // (NEW-031: on the heap)
            tp.play (true); r.play (6);
            const int src = r.proc->player.previewTableSource();
            tp.play (false); r.play (2);
            check (src == prv::kTableSourceBank + 1 && r.proc->player.previewTableRow() == -1 && song.tableBank == bankNow, "HOLD TO PLAY: bank table 02 heard, stopped on release, nothing written" + sz);
            // keys: the list (Delete deletes nothing: PB-002), Tab into the editor, Esc back, Esc closes
            tp.listFocus = true; tp.grabKeyboardFocus(); pump (2);
            tp.setSearch ({}); tp.selectBankSlot (tp.listedSlots().front());
            const int first = tp.bankSlot();
            tp.keyPressed (juce::KeyPress (juce::KeyPress::downKey)); const int second = tp.bankSlot();
            tp.keyPressed (juce::KeyPress (juce::KeyPress::deleteKey));
            check (second != first && song.tableBank[(size_t) second].present() && tp.listFocus, "the list: DOWN picks the next table; DELETE deletes nothing (PB-002)" + sz);
            const auto seqLen = song.sequence.size(); const int lineNow = st.line;
            for (auto ch : { 'a', 'z', '1' }) tp.keyPressed (juce::KeyPress (ch, 0, ch));
            check (song.sequence.size() == seqLen && st.line == lineNow && st.view == V::Table, "letters in the list stop there: the SEQUENCE and the pattern unchanged (PB-010)" + sz);
            tp.keyPressed (juce::KeyPress (juce::KeyPress::tabKey));
            const bool inEditor = ! tp.listFocus;
            tp.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
            const bool backToList = tp.listFocus && st.view == V::Table;
            tp.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (3);
            check (inEditor && backToList && st.view != V::Table, "TAB: the editor; ESC: back to the list; ESC again: the page closes" + sz);
            // the ? help: offline text, the registry's commands, readable, scrollable, Esc closes it and the page has the keys again
            ed.tableNavBtn.onClick(); pump (5);
            const auto undoHelp = r.proc->history.undoCount();
            const auto songBeforeHeld = std::make_unique<decltype (song.tableBank)> (song.tableBank); const auto& songBefore = *songBeforeHeld;   // (NEW-031: on the heap)
            tp.helpButton().triggerClick(); pump (3);
            auto* hp = tp.helpPanel();
            const auto text = tp.helpText();
            bool allCmds = true;
            for (const auto& name : { "HOP - BACK TO ROW Y", "RETRIGGER - IN A TABLE: PLAYS THE NOTE AGAIN", "BIT CRUSH", "AUTO B" }) allCmds = allCmds && text.contains (name);   // (Test Build 6, WP1: the registry's names)
            check (tp.helpShowing() && hp != nullptr && hp->isVisible() && tp.getLocalBounds().contains (hp->getBounds()) && hp->getWantsKeyboardFocus(),
                   "? opens the help inside the page, taking the keyboard" + sz);
            check (allCmds && text.contains ("&XX  TABLE BANK - ") && ! text.contains ("{{") && ! text.contains ("DRAFT") && ! text.contains ("TO FINALISE")
                   && text.contains ("5. GLOBAL TABLE BANK") && text.contains ("7. KEYBOARD SHORTCUTS"), "the help: sections 1-7, the bank section final, the command lines from the registry" + sz);
            check (tp.helpButton().getTooltip().isNotEmpty() && tp.helpButton().getTitle().isNotEmpty(), "the ? button has a tooltip and an accessible name" + sz);
            auto* vp = dynamic_cast<juce::Viewport*> (hp->getChildComponent (1));
            const int y0 = vp != nullptr ? vp->getViewPositionY() : -1;
            hp->keyPressed (juce::KeyPress (juce::KeyPress::pageDownKey));
            const int y1 = vp != nullptr ? vp->getViewPositionY() : -1;
            const bool keysToHelp = tp.keyPressed (juce::KeyPress ('a', 0, 'a')) && tp.row == 0;   // (a key while the help shows goes to the help, never the table)
            tp.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (3);
            check (y1 > y0 && keysToHelp, "the help scrolls (PAGE DOWN); keys go to the help while it shows" + sz);
            check (! tp.helpShowing() && st.view == V::Table && r.proc->history.undoCount() == undoHelp && song.tableBank == songBefore,
                   "ESC closes the help, back on the TABLE page; nothing in the song changed" + sz);
            // the right-click command list: & TABLE BANK, its examples the bank's tables by name
            song.tableBank[4].name = "Stutter"; song.tableBank[4].table.rows[1].cmd = 0xE; song.tableBank[4].table.rows[1].param = 0x90;
            st.view = V::Pattern; ed.refreshAll(); pump (3);
            auto& pat = ed.pattern;
            pat.openCommandMenu (0, 0, 1); pump (2);
            int bankRow = -1;
            for (int i = 0; i < (int) prv::commandList().size(); ++i) if (prv::commandList()[(size_t) i].cmd == prv::kCmdBank) bankRow = i;
            std::vector<uint8_t> ex;
            juce::String said;
            if (pat.picker != nullptr && bankRow >= 0)
            {
                ex = pat.picker->examplesFor (prv::commandList()[(size_t) bankRow]);
                said = pat.picker->describe (prv::kCmdBank, 0x05);
            }
            check (bankRow >= 0 && std::find (ex.begin(), ex.end(), (uint8_t) 0x05) != ex.end() && said.contains ("STUTTER"), "right-click > & TABLE BANK: the bank's tables by name (&05 STUTTER)" + sz);
            pat.closeCommandMenu(); pump (2);
        }
        for (int skin : { 0, 21 })
        {
            // the other skins keep the page working (the shared page; no skin-specific design yet: IA-010)
            Rig r (skin);
            auto& tp = r.ed->tablePage;
            r.ed->keyPressed (juce::KeyPress ('9', juce::ModifierKeys::commandModifier, 0)); pump (5);
            tp.setBankView (true); pump (2);
            const int a = tp.addBankTable();
            tp.showHelp (true); pump (2);
            const bool helpOk = tp.helpShowing();
            tp.showHelp (false); tp.setBankView (false); pump (2);
            check (a == 0 && helpOk && ! tp.bankView(), "skin " + juce::String (skin) + ": both views and the help work on the shared page");
        }
    }
    // ---- Beta 3.1 Test Build 4: issues #3 / #4 (PF-025, PF-026), automation management and recorded automation
    static void automationManagement()
    {
        line ("TB1. AUTOMATION MANAGEMENT AND RECORDING (issues #3, #4): stars, BYPASS / ENABLE, right-click menus, Cmd+Alt+A, REC AUTO points");
        for (int skin : { 22, 0 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& au = ed.automation;
            const juce::String sk = skin == 22 ? " (POLAR)" : " (WORKBENCH)";
            st.block = song.sequence.empty() ? 0 : song.sequence[0]; st.showAutomation = true; ed.refreshAll(); ed.resized(); pump (3);
            au.refresh();
            if (au.targets().empty()) { check (false, "the AUTOMATION list has controls for this track" + sk); continue; }
            const auto tg = au.targets()[0];
            au.selectTarget (0);
            // an envelope for it in this block
            {
                prv::AutoLane l; l.target = tg.target; l.param = tg.param; l.name = tg.name.toStdString(); l.points = { { 0.0f, 0.2f, 0.0f }, { 8.0f, 0.8f, 0.0f } };
                r.proc->withLock ([&] { song.blocks[(size_t) st.block].lanes.push_back (l); });
                au.refresh();
            }
            auto star = [&] { return au.targetList.getRowStar ? au.targetList.getRowStar (0) : juce::Colours::transparentBlack; };
            const auto none = au.targetList.getRowStar ? au.targetList.getRowStar (std::min (1, (int) au.targets().size() - 1)) : juce::Colours::red;
            check (star() == prv::ui::AutomationPanel::activeStar() && (au.targets().size() < 2 || none.isTransparent()), "a cyan star on the automated control only" + sk);
            const auto undo0 = r.proc->history.undoCount();
            check (au.setLaneBypass (tg.target, tg.param, true) && au.laneBypassed (tg.target, tg.param) && star() == prv::ui::AutomationPanel::bypassedStar()
                   && r.proc->history.undoCount() == undo0 + 1, "BYPASS: kept, a grey star, one undo step" + sk);
            au.setAutomatedOnly (true);
            const bool listed = ! au.targets().empty() && au.targets()[0].target == tg.target;
            au.setAutomatedOnly (false);
            check (listed, "AUTOMATED ONLY lists the bypassed envelope too" + sk);
            auto names = [] (const std::vector<prv::ui::MenuItem>& v) { juce::StringArray a; for (auto& m : v) a.add (m.name); return a; };
            const auto off = names (au.laneMenuItems (tg.target, tg.param, [] {}));
            r.proc->history.undo();
            const auto on = names (au.laneMenuItems (tg.target, tg.param, [] {}));
            check (! au.laneBypassed (tg.target, tg.param) && star() == prv::ui::AutomationPanel::activeStar(), "UNDO: enabled again, a cyan star" + sk);
            check (off.joinIntoString ("|").contains ("ENABLE") && on.joinIntoString ("|").contains ("BYPASS") && on.joinIntoString ("|").contains ("CLEAR") && on.joinIntoString ("|").contains ("EDIT"),
                   "the menu: EDIT, BYPASS (ENABLE when bypassed), CLEAR" + sk);
            check (ed.mixer.automationItems && ed.enginePage.automationItems && ed.mixer.automationItems (tg.target, tg.param).size() == 3, "the mixer's and the instrument page's controls offer the same three on their right-click" + sk);
            // the list's right-click, and Cmd+Alt+A: the host's own menu (a plug-in's window may keep the right-click)
            juce::String title; juce::StringArray got;
            auto keepHook = prv::ui::menuHook();
            prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& n, std::function<void (int)>) { title = t; got = n; };
            au.showRowMenu (0);
            const bool rowMenu = got.joinIntoString ("|").contains ("BYPASS");
            ed.lastTouched = { tg.target, tg.param };
            title = {}; got.clear();
            ed.keyPressed (juce::KeyPress ('A', juce::ModifierKeys::commandModifier | juce::ModifierKeys::altModifier, 'a'));
            prv::ui::menuHook() = keepHook;
            check (rowMenu && title.contains ("LAST CONTROL") && got.size() == 4 && got[0].contains ("AUTOMATE"), "right-click in the list, and Cmd+Alt+A for the last control moved: the same actions" + sk);
            // persistence: a bypassed envelope comes back bypassed (v40)
            au.setLaneBypass (tg.target, tg.param, true);
            const auto bytes = prv::writeSong (song);
            auto backHeld = std::make_unique<prv::Song>(); auto& back = *backHeld; juce::String err;
            const bool read = prv::readSong (bytes.getData(), bytes.getSize(), back, err);
            const auto* bl = read ? back.blocks[(size_t) st.block].lane (tg.target, tg.param) : nullptr;
            check (bl != nullptr && bl->bypass && bl->points.size() == 2, "saved and opened again: still bypassed, its points as they were" + sk);
            // CLEAR from the menu's action
            check (au.clearLaneFor (tg.target, tg.param) && au.lane() == nullptr && star().isTransparent(), "CLEAR: the envelope goes, and its star" + sk);
            r.proc->history.undo();
            check (au.lane() != nullptr, "UNDO brings it back" + sk);
            // REC AUTO: points at the play position of the block playing, one undo step a pass; a control learned as a knob is not written
            if (skin == 22)
            {
                const int t2 = au.targets().size() > 1 ? 1 : 0;
                const auto rt = au.targets()[(size_t) t2];
                r.proc->withLock ([&] { auto& v = song.blocks[(size_t) st.block].lanes; v.erase (std::remove_if (v.begin(), v.end(), [&] (const prv::AutoLane& x) { return x.target == rt.target && x.param == rt.param; }), v.end()); });
                r.proc->withLock ([&] { r.proc->player.playBlock (st.block); }); r.play (4);
                const auto undoRec = r.proc->history.undoCount();
                int wrote = 0;
                for (int k = 0; k < 6; ++k) { wrote += au.recordPoint (rt.target, rt.param, 0.1f + 0.15f * (float) k, "TEST CONTROL") ? 1 : 0; r.play (20); }
                const int playing = r.proc->player.uiEnvBlock.load();
                const auto* rl = playing >= 0 ? song.blocks[(size_t) playing].lane (rt.target, rt.param) : nullptr;
                check (wrote == 6 && rl != nullptr && rl->points.size() >= 5 && r.proc->history.undoCount() == undoRec + 1, "REC AUTO: each move a point in the block playing's envelope; one undo step for the pass" + sk);
                au.endRecordPass();
                song.mixer.trackAuto[0][0].target = rt.target; song.mixer.trackAuto[0][0].param = rt.param;
                check (au.recordedAsCommand (rt.target, rt.param) && ! au.recordPoint (rt.target, rt.param, 0.5f, "TEST CONTROL"), "a control learned as a knob (recorded as V / J) is never written as an envelope too" + sk);
                song.mixer.trackAuto[0][0] = prv::AutoTarget {};
                r.proc->withLock ([&] { r.proc->player.stop(); }); r.play (2);
                check (! au.recordPoint (rt.target, rt.param, 0.5f, "TEST CONTROL"), "stopped: nothing is recorded" + sk);
            }
        }
    }
    // ---- Beta 3.1 Test Build 4: PG-022 (issue #6), POLAR's separate EQ and FX pages and rotary built-in effect controls
    static void eqFxPages (const juce::File& out)
    {
        line ("TB2. EQ AND FX PAGES (PG-022, issue #6): LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE; EQ full width; FX slots, macros, signal path; rotary knobs");
        using V = PaulaProcessor::EditorState::View;
        for (auto size : { juce::Point<int> { 1024, 700 }, juce::Point<int> { 1440, 940 }, juce::Point<int> { 2560, 1440 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& ip = ed.instruments; auto& mx = ed.mixer;
            const juce::String sz = " (POLAR, " + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            st.instrument = 0; ed.refreshAll(); ed.resized(); pump (3);
            std::vector<juce::Component*> keys { &ip.loadBtn, &ip.editBtn, &ip.paramsBtn, &ip.eqOnlyBtn, &ip.fxOnlyBtn, &ip.loopBtn, &ip.moreBtn };
            bool order = true, inside = true, apart = true;
            for (size_t i = 0; i < keys.size(); ++i)
            {
                inside = inside && keys[i]->isVisible() && ip.getLocalBounds().contains (keys[i]->getBounds()) && keys[i]->getWidth() > 0;
                if (i > 0) order = order && keys[i]->getX() > keys[i - 1]->getX() && keys[i]->getY() == keys[0]->getY();
                for (size_t j = i + 1; j < keys.size(); ++j) apart = apart && ! keys[i]->getBounds().intersects (keys[j]->getBounds());
            }
            check (order && inside && apart && ! ip.fxBtn.isVisible(), "the instrument keys: LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE in one row, inside the panel, none overlapping; no EQ/FX" + sz);
            const auto seqBounds = ed.sequence.getBounds();
            ip.eqOnlyBtn.onClick(); pump (4);
            check (st.view == V::Mixer && mx.eqView() && mx.eqGraph.isVisible() && ! mx.chInsert[0].isVisible() && ! mx.macroBar[0]->isVisible()
                   && mx.eqGraph.getWidth() >= mx.getWidth() * 85 / 100 && ed.sequence.getBounds() == seqBounds && ed.instruments.isVisible(),
                   "EQ: the EQ and its spectrum full width, no effects or routing beside them; SEQUENCE, BLOCK and INSTRUMENTS where they were" + sz);
            if (size.x == 1440 && out != juce::File()) { auto img = ed.createComponentSnapshot (ed.getLocalBounds()); juce::FileOutputStream os (out.getChildFile ("tb4_eq_page_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os); }
            // a built-in effect in slot 2: the FX page opens on it (the first slot holding one), its controls as knobs
            r.proc->withLock ([&] { song.mixer.inst[0][1].type = prv::FxType::Delay; });
            r.proc->updateMixerEffects();
            ip.fxOnlyBtn.onClick(); pump (4);
            bool tabs = true;
            for (int k = 0; k < prv::kInstInserts; ++k) tabs = tabs && mx.fxTabBtn[k].isVisible() && mx.getLocalBounds().contains (mx.fxTabBtn[k].getBounds());
            check (st.view == V::Mixer && mx.fxView() && mx.fxTab() == 1 && tabs && mx.fxTabBtn[1].getToggleState() && mx.fxTabBtn[0].getButtonText().contains ("EMPTY"),
                   "FX: three slots across the top, the first one holding an effect picked (2: DELAY)" + sz);
            int knobs = 0; bool knobsOk = true;
            for (int i = 0; i < prv::kFxParams; ++i)
                if (mx.param[i]->isVisible())
                {
                    ++knobs;
                    const auto b = mx.param[i]->getBounds();
                    knobsOk = knobsOk && mx.param[i]->rotary && b.getWidth() <= b.getHeight() * 2 && mx.getLocalBounds().contains (b);
                    for (int j = i + 1; j < prv::kFxParams; ++j) if (mx.param[j]->isVisible()) knobsOk = knobsOk && ! b.intersects (mx.param[j]->getBounds());
                }
            check (knobs >= 2 && knobsOk, "the built-in effect's controls are knobs (" + juce::String (knobs) + "), inside the page, none overlapping" + sz);
            bool macros = true;
            for (int k = 0; k < prv::kInstMacros; ++k) macros = macros && mx.macroBar[k]->isVisible() && mx.macroBtn[k]->isVisible() && mx.getLocalBounds().contains (mx.macroBar[k]->getBounds());
            check (macros && mx.sigPathBtn.isVisible() && ! mx.detachBtn.isVisible(), "the four MACROs and SIGNAL PATH along the bottom; no DETACH for a built-in effect" + sz);
            const int knobH = mx.param[0]->getHeight();
            mx.setSignalPathOpen (false); pump (2);
            const bool folded = mx.sigPathArea.isEmpty() && mx.param[0]->getHeight() >= knobH;
            mx.setSignalPathOpen (true); pump (2);
            check (folded && ! mx.sigPathArea.isEmpty(), "SIGNAL PATH folds to its key and opens again" + sz);
            if (size.x == 1440 && out != juce::File()) { auto img = ed.createComponentSnapshot (ed.getLocalBounds()); juce::FileOutputStream os (out.getChildFile ("tb4_fx_page_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os); }
            // a knob keeps its range, value and undo: a drag changes the effect's parameter by the same function as the bar did
            std::vector<float> before (std::begin (song.mixer.inst[0][1].p), std::end (song.mixer.inst[0][1].p));
            auto nowP = [&] { return std::vector<float> (std::begin (song.mixer.inst[0][1].p), std::end (song.mixer.inst[0][1].p)); };
            const auto undo0 = r.proc->history.undoCount();
            auto* k0 = mx.param[0].get();
            k0->mouseDown (mouseAt (*k0, k0->getLocalBounds().getCentre().toFloat()));
            k0->mouseDrag (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), k0->getLocalBounds().getCentre().toFloat().translated (0, -40), juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, k0, k0, juce::Time::getCurrentTime(), k0->getLocalBounds().getCentre().toFloat(), juce::Time::getCurrentTime(), 1, false));
            k0->mouseUp (mouseAt (*k0, k0->getLocalBounds().getCentre().toFloat()));
            pump (2);
            const bool moved = nowP() != before && r.proc->history.undoCount() > undo0;
            r.proc->history.undo(); pump (2);
            check (moved && nowP() == before, "a knob drag changes the effect (an undo step); UNDO puts it back" + sz);
            // another slot: picked by its key; an empty one shows the effect chooser
            mx.fxTabBtn[2].onClick(); pump (2);
            check (mx.fxView() && mx.fxTab() == 2 && mx.effectBtn.isVisible(), "slot 3 (empty): picked by its key; the effect chooser there" + sz);
            // EQ again from FX: the EQ page
            ip.eqOnlyBtn.onClick(); pump (3);
            check (mx.eqView() && ! mx.fxTabBtn[0].isVisible() && ! mx.sigPathBtn.isVisible(), "EQ from the FX page: the EQ page, the FX page's keys gone" + sz);
        }
        for (int skin : { 21, 0 })
        {
            Rig r (skin);
            auto& ip = r.ed->instruments;
            check (ip.fxBtn.isVisible() && ! ip.eqOnlyBtn.isVisible() && ! ip.fxOnlyBtn.isVisible(), "skin " + juce::String (skin) + ": EQ/FX as before (POLAR-first; IA-012)");
        }
    }
    // ---- (Test Build 4 owner feedback, NEW-037 / NEW-038) the two FX editor defects, reproduced with the window on the
    // screen: the editors embed only into a page that is showing, which no earlier test had (they never put the window on
    // the desktop, and had no plug-in)
    static juce::DocumentWindow* pluginWindowFor (juce::AudioProcessor* p)
    {
        auto& d = juce::Desktop::getInstance();
        for (int i = 0; i < d.getNumComponents(); ++i)
            if (auto* w = dynamic_cast<juce::DocumentWindow*> (d.getComponent (i)))
                if (auto* e = dynamic_cast<juce::AudioProcessorEditor*> (w->getContentComponent()); e != nullptr && e->getAudioProcessor() == p)
                    return w;
        return nullptr;
    }
    // (TB6 WP15, NEW-043: these checks fail natively on Windows only, cause not established) a failing check's line carries the
    // editor area's state, then whether it comes right after the queued messages (settle) and after another 500 ms - so the next
    // native run's log (it shows FAIL lines only) can tell a late message from a page that never embeds. Only when it failed:
    // a passing run does exactly what it did before
    static juce::String editorAreaState (prv::ui::MixerPage& mx)
    {
        auto& a = mx.pluginEditorArea();
        auto* top = a.getTopLevelComponent();
        return " [NEW-043 state: area " + juce::String (a.isShowing() ? "showing" : "not showing") + " " + juce::String (a.getWidth()) + "x" + juce::String (a.getHeight())
             + (a.isVisible() ? "" : " hidden") + ", page " + (mx.isShowing() ? "showing" : "not showing") + ", window " + (top != nullptr && top->getPeer() != nullptr ? (top->getPeer()->isMinimised() ? "minimised" : "has a peer") : "no peer")
             + ", slot " + juce::String (mx.effectSlot()) + (mx.slotDetached (mx.effectSlot()) ? " detached" : "") + (a.tooBig() ? ", too big" : "")
             + ", editors made " + juce::String ((int) a.editorsMade) + "]";
    }
    static juce::String lateAnswer (std::function<bool()> cond)
    {
        if (cond()) return {};
        settle();
        if (cond()) return " - after the queued messages (settle): yes";
        pump (500);
        return cond() ? " - after the queued messages: no; 500 ms later: yes" : " - after the queued messages and 500 ms more: still no";
    }
    static int chooseTestEffect (prv::ui::MixerPage& mx, const juce::String& name)
    {
        mx.refreshPluginList();
        for (int i = 0; i < (int) mx.pluginChoices.size(); ++i)
            if (mx.pluginChoices[(size_t) i].name == name) { mx.choosePlugin (i); return i; }
        return -1;
    }
    static void editorReproduction()
    {
        // (MOD-V4 C, M-9) the historical presentation - embed / DETACH / ATTACH / EXPAND, PW.4 and earlier builds - kept for traceability: the
        // product is floating only (PluginEditorArea::floatingOnly); these checks run the earlier path on purpose
        const juce::ScopedValueSetter<bool> historicalPresentation (prv::ui::PluginEditorArea::floatingOnly, false);
        const juce::ScopedValueSetter<bool> historicalLayout (prv::ui::modV4Default(), false);   // (M-5: and the layout it shipped with - no fixed dock)
        line ("TB5. FX PLUG-IN EDITOR DEFECTS (TB4 owner feedback, NEW-037 / NEW-038): reproduced with the window on the screen");
        using namespace prv_test;
        Rig r (22, 1440, 940);
        r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); r.ed->setVisible (true); pump (60);
        // (NEW-043, Test Build 6 run 49193381669's diagnostics: on Windows this page's editor area is 838 x 238 - 256 tall on Linux and
        // macOS - so a 240-high editor is rightly too big there and goes to its own window (NEW-040 / 041), and these NEW-037 / 038
        // checks, which need it in the page, failed. 220 high, as editorPresentation's PRV FX A that passes on Windows)
        addTestPlugins (r.proc->pluginHost, { { "PRV FX A", false, 480, 220, false }, { "PRV FX B", false, 700, 400, true, juce::Colour (0xff704030) },
                                              { "PRV FX ASYNC", false, 500, 220, false, juce::Colour (0xff307040) } });
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& ip = ed.instruments; auto& mx = ed.mixer;
        st.instrument = 0; ed.refreshAll(); ed.resized(); pump (3);
        ip.fxOnlyBtn.onClick(); pump (5);
        check (mx.fxView() && mx.isShowing(), "the FX page of instrument 01 is on the screen");
        // NEW-037: a plug-in loaded on the FX page shows its editor at once
        chooseTestEffect (mx, "PRV FX A"); pump (5);
        juce::AudioProcessor* fxA = r.proc->pluginAt (mx.effectSlot()) != nullptr ? &r.proc->pluginAt (mx.effectSlot())->instance() : nullptr;
        {
            const bool ok = fxA != nullptr && mx.editorEmbedded();
            const juce::String why = ok ? juce::String() : editorAreaState (mx) + lateAnswer ([&] { return mx.editorEmbedded(); });
            check (ok, "NEW-037: a plug-in loaded on the FX page - its editor in the page at once, no leaving and coming back" + why);
        }
        ed.setView (PaulaProcessor::EditorState::View::Pattern); pump (3);
        ip.fxOnlyBtn.onClick(); pump (5);
        {
            const bool ok = mx.editorEmbedded();
            const juce::String why = ok ? juce::String() : editorAreaState (mx) + lateAnswer ([&] { return mx.editorEmbedded(); });
            check (ok, "NEW-037: (the owner's way round it: leave the page and come back - the editor is there)" + why);
        }
        mx.fxTabBtn[1].onClick(); pump (3);
        chooseTestEffect (mx, "PRV FX ASYNC"); pump (40);
        check (r.proc->pluginAt (mx.effectSlot()) != nullptr && mx.editorEmbedded(), "NEW-037: a plug-in that loads in the background (as an AUv3) - its editor in the page once it has loaded");
        // NEW-038: DETACH - the editor in a window of its own, in front; closing that window leaves the editor somewhere
        mx.fxTabBtn[0].onClick(); pump (3);
        mx.detachBtn.onClick(); pump (5);
        auto* w = pluginWindowFor (fxA);
        {
            const bool ok = w != nullptr && w->isShowing() && ! mx.editorEmbedded();
            juce::String why;
            if (! ok)
            {
                why = editorAreaState (mx) + " [window " + (w == nullptr ? juce::String ("none") : juce::String (w->isVisible() ? "visible" : "not visible") + ", " + (w->isShowing() ? "showing" : "not showing")
                      + ", " + (w->getPeer() == nullptr ? "no peer" : w->getPeer()->isMinimised() ? "minimised" : "peer") + ", " + w->getScreenBounds().toString()) + "]"
                    + lateAnswer ([&] { auto* w2 = pluginWindowFor (fxA); return w2 != nullptr && w2->isShowing() && ! mx.editorEmbedded(); });
                w = pluginWindowFor (fxA);
            }
            check (ok, "NEW-038: DETACH - the editor in a window of its own, on the screen" + why);
        }
        if (w != nullptr) w->closeButtonPressed();
        pump (5);
        check (pluginWindowFor (fxA) != nullptr || mx.editorEmbedded(), "NEW-038: its window closed - the editor back in the page (it is in neither: it has disappeared)");
        // NEW-038: a stale close: the window's close is handled after ATTACH has put a new editor in the page
        mx.setDetached (false); pump (5);
        mx.setDetached (true); pump (5);
        if (auto* w2 = pluginWindowFor (fxA)) w2->closeButtonPressed();   // (its close goes on the message queue)
        mx.setDetached (false);                                              // ATTACH before that is handled
        pump (5);
        check (mx.editorEmbedded(), "NEW-038: a window closing late never takes away the editor ATTACH has just put in the page");
        // (the window leaves the screen as the app's does: its pages - and their editors - go before its native window)
    }
    // ---- (Test Build 4 owner feedback: NEW-037, NEW-038, PG-025) the shared editor presentation for effect and instrument
    // plug-ins, through the brief's s6 list with the in-process test plug-ins (the real AU / VST3 checks: nativeEditors)
    static bool chooseTestInstrument (prv::ui::SynthPage& sp, const juce::String& name)
    {
        sp.opened (true); pump (3);
        for (int i = 0; i < sp.choiceCount(); ++i)
            if (sp.rowText (i).containsIgnoreCase (name)) { sp.choose (i); pump (5); return true; }
        return false;
    }
    static void snap (prv::ui::MixerPage& mx, juce::Component& ed, const juce::File& out, const juce::String& name)
    {
        juce::ignoreUnused (mx);
        if (out == juce::File()) return;
        auto img = ed.createComponentSnapshot (ed.getLocalBounds());
        juce::FileOutputStream os (out.getChildFile (name)); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    static void editorPresentation (const juce::File& out)
    {
        // (MOD-V4 C, M-9) the historical presentation - embed / DETACH / ATTACH / EXPAND, PW.4 and earlier builds - kept for traceability: the
        // product is floating only (PluginEditorArea::floatingOnly); these checks run the earlier path on purpose
        const juce::ScopedValueSetter<bool> historicalPresentation (prv::ui::PluginEditorArea::floatingOnly, false);
        const juce::ScopedValueSetter<bool> historicalLayout (prv::ui::modV4Default(), false);   // (M-5: and the layout it shipped with - no fixed dock)
        line ("TB6. PLUG-IN EDITORS: THE SHARED HOST FOR EFFECTS AND INSTRUMENTS (TB4 owner feedback, NEW-037 / NEW-038 / PG-025), the s6 list");
        using namespace prv_test;
        using V = PaulaProcessor::EditorState::View;
        const int editors0 = TestPluginCounters::editorsAlive.load(), instances0 = TestPluginCounters::instancesAlive.load();
        {
            Rig r (22, 1440, 940);
            r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); r.ed->setVisible (true); pump (60);
            addTestPlugins (r.proc->pluginHost, {
                { "PRV FX A", false, 480, 220, false }, { "PRV FX B", false, 700, 400, true, juce::Colour (0xff704030) },
                { "PRV FX ASYNC", false, 500, 220, false, juce::Colour (0xff307040) }, { "PRV FX BIG", false, 1300, 900, false, juce::Colour (0xff603060) },
                { "PRV SYNTH A", true, 560, 200, false, juce::Colour (0xff304070) }, { "PRV SYNTH B", true, 900, 500, true, juce::Colour (0xff407030) },
                { "PRV SYNTH BIG", true, 1300, 900, false, juce::Colour (0xff703040) } });
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& ip = ed.instruments; auto& mx = ed.mixer; auto& sp = ed.synthPage;
            auto& host = r.proc->pluginHost; auto& song = r.proc->song;
            auto fxAt = [&] (int slot) -> juce::AudioPluginInstance* { auto* pe = r.proc->pluginAt (slot); return pe != nullptr ? &pe->instance() : nullptr; };
            auto synthAt = [&] (int i) -> juce::AudioPluginInstance* { auto* sy = r.proc->synthAt (i); return sy != nullptr ? &sy->instance() : nullptr; };
            auto mxEd = [&] { return mx.pluginEditorArea().editor(); };
            auto spEd = [&] { return sp.pluginEditorArea().editor(); };
            auto alive = [] { return TestPluginCounters::editorsAlive.load(); };
            auto shownFor = [] (juce::AudioProcessorEditor* e, juce::AudioProcessor* p) { return e != nullptr && p != nullptr && e->getAudioProcessor() == p && e->isShowing(); };
            auto inside = [] (juce::Component* e, juce::Component& area) { return e != nullptr && area.getLocalBounds().contains (e->getBoundsInParent()); };
            auto openFx = [&] (int ins, int k) { st.instrument = ins; ed.refreshAll(); ip.fxOnlyBtn.onClick(); pump (4); mx.fxTabBtn[k].onClick(); pump (4); };
            auto openSynth = [&] (int ins) { st.instrument = ins; ed.refreshAll(); ed.setView (V::Synth); pump (6); };
            auto play = [&] (int blocks) { r.play (blocks); };

            // ---- FX: 3. an editor at once (loaded, picked by its slot)
            openFx (0, 0);
            chooseTestEffect (mx, "PRV FX A"); pump (4);
            const int sA = mx.effectSlot();
            auto* fxA = fxAt (sA);
            check (shownFor (mxEd(), fxA) && inside (mxEd(), mx.pluginEditorArea()) && mx.detachBtn.isVisible() && mx.fxTabBtn[0].getButtonText().contains ("PRV FX A"),
                   "FX: a plug-in loaded - its own editor in the page at once, inside the editor area; the slot's key names it, DETACH shown (s6.3)");
            check (mxEd() != nullptr && mxEd()->getWidth() == 480 && mxEd()->getHeight() == 220,
                   "FX: an editor that fits is shown at its own size (480 x 220), centred - not stretched (area " + mx.pluginEditorArea().getBounds().toString() + ")");
            snap (mx, ed, out, "tb6_fx_embedded_polar.png");
            if (std::getenv ("UI2_PLANT_EDITOR_UAF") != nullptr)
            {
                // (the sanitizer run's planted control: an editor read after DETACH has deleted it - ASan must report it.
                // Never set by the workflow's real run)
                auto* stale = mxEd();
                mx.detachBtn.onClick(); pump (2);
                volatile int w = stale->getWidth();
                juce::ignoreUnused (w);
            }
            mx.fxTabBtn[1].onClick(); pump (3);
            chooseTestEffect (mx, "PRV FX B"); pump (4);
            const int sB = mx.effectSlot();
            auto* fxB = fxAt (sB);
            const auto areaB = mx.pluginEditorArea().getLocalBounds();
            check (shownFor (mxEd(), fxB) && inside (mxEd(), mx.pluginEditorArea()) && std::abs ((double) mxEd()->getWidth() / mxEd()->getHeight() - 700.0 / 400.0) < 0.02,
                   "FX: a resizable editor bigger than the area - made smaller by itself, in proportion (" + juce::String (mxEd() ? mxEd()->getWidth() : 0) + " x " + juce::String (mxEd() ? mxEd()->getHeight() : 0) + " in " + juce::String (areaB.getWidth()) + " x " + juce::String (areaB.getHeight()) + ")");
            // 4. switching between occupied slots
            bool switching = true;
            for (int n = 0; n < 6; ++n)
            {
                mx.fxTabBtn[n % 2].onClick(); pump (2);
                switching = switching && shownFor (mxEd(), n % 2 == 0 ? fxA : fxB) && alive() - editors0 == 1;
            }
            check (switching, "FX: switching between the two occupied slots six times - each time that slot's editor, one editor alive (s6.4)");
            // async: an AUv3-like plug-in that loads in the background
            mx.fxTabBtn[2].onClick(); pump (2);
            chooseTestEffect (mx, "PRV FX ASYNC");
            const bool waiting = mxEd() == nullptr;
            pump (40);
            const int sC = mx.effectSlot();
            check (waiting && shownFor (mxEd(), fxAt (sC)), "FX: a plug-in loading in the background - its editor in the page as soon as it has loaded (no leaving the page)");
            // a stale background load: a newer choice for the slot wins, the older completion is dropped
            const auto staleLoads0 = host.staleAsyncLoads;
            chooseTestEffect (mx, "PRV FX A"); pump (3);
            chooseTestEffect (mx, "PRV FX ASYNC");       // (starts loading in the background...)
            chooseTestEffect (mx, "PRV FX A");           // (... and the slot is given another plug-in at once)
            pump (40);
            check (host.staleAsyncLoads > staleLoads0 && shownFor (mxEd(), fxAt (sC)) && fxAt (sC)->getName() == "PRV FX A",
                   "FX: a background load finishing after the slot was given another plug-in - dropped; the slot's editor is the newer one's (s6.20)");
            chooseTestEffect (mx, "PRV FX ASYNC"); pump (40);

            // ---- 6, 13, 17: DETACH / ATTACH ten times - the same processor, its settings, its sound, one editor at a time
            mx.fxTabBtn[0].onClick(); pump (2);
            if (auto* tp = asTest (fxA)) { tp->marker = 4242; *tp->gain = 0.8f; }
            const int made0 = prv_test::TestPluginCounters::instancesMade.load();
            const int blocks0 = asTest (fxA) != nullptr ? asTest (fxA)->blocks.load() : 0;
            bool cycles = true, oneEditor = true;
            for (int n = 0; n < 10; ++n)
            {
                mx.detachBtn.onClick(); pump (2); play (2);
                auto* w = pluginWindowFor (fxA);
                cycles = cycles && w != nullptr && w->isShowing() && mxEd() == nullptr && mx.slotDetached (sA) && mx.detachBtn.getButtonText() == "ATTACH";
                oneEditor = oneEditor && alive() - editors0 == 1;
                mx.detachBtn.onClick(); pump (2); play (2);
                cycles = cycles && pluginWindowFor (fxA) == nullptr && shownFor (mxEd(), fxA) && ! mx.slotDetached (sA) && mx.detachBtn.getButtonText() == "DETACH";
                oneEditor = oneEditor && alive() - editors0 == 1;
            }
            check (cycles, "FX: DETACH / ATTACH ten times - its own window on the screen, then back in the page; the key says which (s6.6)");
            check (oneEditor, "FX: only ever one editor of the plug-in (never one in the page and one in a window)");
            check (fxAt (sA) == fxA && prv_test::TestPluginCounters::instancesMade.load() == made0 && asTest (fxA) != nullptr && asTest (fxA)->marker == 4242
                   && std::abs (asTest (fxA)->gain->get() - 0.8f) < 1e-6f,
                   "FX: the same processor throughout - never made again; its settings kept (s6.13)");
            check (asTest (fxA) != nullptr && asTest (fxA)->blocks.load() - blocks0 >= 40,
                   "FX: audio processed through every change of presentation (" + juce::String (asTest (fxA) ? asTest (fxA)->blocks.load() - blocks0 : 0) + " blocks; s6.17)");
            // 7. its window closed by hand: the editor back in the page; DETACH opens it again
            mx.detachBtn.onClick(); pump (2);
            // (Windows candidate 1, run 49276934790: s6.7 and the five checks after it failed on Windows; NEW-042) the close
            // is delivered as a message (PluginWindow::closeButtonPressed posts it): waited for with settle(), never a fixed pump
            if (auto* w = pluginWindowFor (fxA)) w->closeButtonPressed();
            settle(); pump (4);
            check (pluginWindowFor (fxA) == nullptr && shownFor (mxEd(), fxA) && ! mx.slotDetached (sA) && mx.detachBtn.getButtonText() == "DETACH",
                   "FX: its window closed with its close button - the editor back in the page, the key DETACH again (s6.7)");
            mx.detachBtn.onClick(); pump (2);
            check (pluginWindowFor (fxA) != nullptr && pluginWindowFor (fxA)->isShowing(), "FX: ... and DETACH opens its window again");
            // 20. a late close: handled after ATTACH has put a new editor in the page - nothing happens to it
            const auto stale0 = host.staleWindowCloses;
            if (auto* w = pluginWindowFor (fxA)) w->closeButtonPressed();
            mx.detachBtn.onClick();   // (ATTACH, before that close is handled)
            settle(); pump (4);
            check (shownFor (mxEd(), fxA) && host.staleWindowCloses == stale0 + 1, "FX: a window's close handled after ATTACH - dropped as stale; the editor just attached stays (s6.20)");

            // ---- 8. leaving the FX page and coming back; a detached window stays while the page is left
            ed.setView (V::Pattern); pump (3);
            const bool goneWhenLeft = mxEd() == nullptr && alive() == editors0;
            ip.fxOnlyBtn.onClick(); pump (4); mx.fxTabBtn[0].onClick(); pump (3);
            check (goneWhenLeft && shownFor (mxEd(), fxA), "FX: the page left - its editor goes (the plug-in plays on); back - the editor is there again (s6.8)");
            mx.detachBtn.onClick(); pump (2);
            ed.setView (V::Pattern); pump (3);
            const bool stays = pluginWindowFor (fxA) != nullptr && pluginWindowFor (fxA)->isShowing();
            ip.fxOnlyBtn.onClick(); pump (4); mx.fxTabBtn[0].onClick(); pump (3);
            check (stays && mx.slotDetached (sA) && mxEd() == nullptr && mx.detachBtn.getButtonText() == "ATTACH",
                   "FX: a DETACHed editor's window stays while the page is left; back on the page it is still detached (ATTACH)");

            // ---- 10. a detached plug-in replaced, then removed
            chooseTestEffect (mx, "PRV FX B"); pump (4);
            auto* fxA2 = fxAt (sA);
            check (fxA2 != nullptr && fxA2 != fxA && pluginWindowFor (fxA2) != nullptr && pluginWindowFor (fxA2)->isShowing() && mxEd() == nullptr && mx.slotDetached (sA),
                   "FX: a detached plug-in replaced - the new one's editor opens in its window (the slot stays detached) (s6.10)");
            mx.chooseType (prv::FxType::None); pump (4);
            check (fxAt (sA) == nullptr && pluginWindowFor (fxA2) == nullptr && ! mx.slotDetached (sA) && ! mx.detachBtn.isVisible() && alive() - editors0 == 0,
                   "FX: ... then removed - its window goes, the slot is no longer detached, no editor left (s6.10)");
            // 9. an embedded plug-in replaced, then removed; DEFAULTS and UNDO (a new processor each time) - the editor follows at once
            chooseTestEffect (mx, "PRV FX A"); pump (4);
            fxA = fxAt (sA);
            chooseTestEffect (mx, "PRV FX ASYNC"); pump (40);
            const bool replaced = shownFor (mxEd(), fxAt (sA)) && fxAt (sA)->getName() == "PRV FX ASYNC";
            r.proc->history.undo(); pump (40);
            const bool undone = shownFor (mxEd(), fxAt (sA)) && fxAt (sA)->getName() == "PRV FX A";
            mx.defaultsBtn.onClick(); pump (4);
            const bool defaults = shownFor (mxEd(), fxAt (sA));
            check (replaced && undone && defaults, "FX: an embedded plug-in replaced, UNDO, DEFAULTS - each new processor's editor in the page at once (s6.9)");
            mx.chooseType (prv::FxType::None); pump (4);
            check (mxEd() == nullptr && alive() == editors0 && ! mx.detachBtn.isVisible(), "FX: an embedded plug-in removed - its editor goes with it (s6.9)");
            chooseTestEffect (mx, "PRV FX A"); pump (4);
            fxA = fxAt (sA);

            // ---- too big for the page, even expanded, and not resizable: its own window at once (the expanded view tried
            // first, the page left as it was); its window closed by hand - the page says so, and nothing opens it unasked
            mx.fxTabBtn[1].onClick(); pump (2);
            const auto triesBig0 = mx.pluginEditorArea().expandTries;
            chooseTestEffect (mx, "PRV FX BIG"); pump (6);
            auto* fxBig = fxAt (mx.effectSlot());
            const bool bigWindow = pluginWindowFor (fxBig) != nullptr && mxEd() == nullptr && mx.pluginEditorArea().tooBig() && mx.slotDetached (mx.effectSlot())
                                   && mx.pluginEditorArea().expandTries > triesBig0 && ! mx.editorExpanded();
            if (auto* w = pluginWindowFor (fxBig)) w->closeButtonPressed();
            pump (4);
            check (bigWindow && pluginWindowFor (fxBig) == nullptr && mxEd() == nullptr && mx.pluginEditorArea().tooBig() && mx.detachBtn.getButtonText() == "DETACH",
                   "FX: an editor too big for the page that can't be resized - just loaded, in its own window at once; closed, the page says so (never cropped or scaled)");
            mx.fxTabBtn[0].onClick(); pump (2); mx.fxTabBtn[1].onClick(); pump (2);
            check (pluginWindowFor (fxBig) == nullptr && mxEd() == nullptr, "FX: ... picked again by its slot - no window opened unasked");
            mx.detachBtn.onClick(); pump (2);
            check (pluginWindowFor (fxBig) != nullptr, "FX: ... DETACH shows it in its own window");
            const auto triesBig1 = mx.pluginEditorArea().expandTries;
            mx.detachBtn.onClick(); pump (4);   // ATTACH: still too big, even expanded - its window stays; the page says why
            auto* wBig = pluginWindowFor (fxBig);
            check (wBig != nullptr && wBig->isVisible() && mxEd() == nullptr && mx.slotDetached (mx.effectSlot()) && mx.pluginEditorArea().tooBig()
                       && mx.detachBtn.getButtonText() == "ATTACH" && mx.pluginEditorArea().expandTries > triesBig1 && ! mx.editorExpanded() && fxAt (mx.effectSlot()) == fxBig,
                   "FX (NEW-041): ... ATTACH - too big even expanded: its window stays, visible; the page says why and is left as it was; the plug-in the same");
            snap (mx, ed, out, "tb6_fx_too_big_polar.png");
            if (auto* w = pluginWindowFor (fxBig)) w->closeButtonPressed();
            pump (3);
            mx.chooseType (prv::FxType::None); pump (3);

            // ---- 14. automation and modulation: one event per movement, embedded or detached; mappings unchanged
            mx.fxTabBtn[0].onClick(); pump (2);
            r.proc->withLock ([&] { song.mixer.instMacro[0][0].route[0] = { sA, 1, 0.5f, 0.25f, "PRV FX A: TONE" }; });
            const auto macro0 = song.mixer.instMacro[0][0].route[0].target;
            auto movesRecorded = [&]
            {
                (void) host.takeParamEvents();
                asTest (fxA)->tone->setValueNotifyingHost (0.61f);
                int n = 0; for (auto& e : host.takeParamEvents()) if (e.plugin == fxA && e.index == 1 && e.kind == 0) ++n;
                return n;
            };
            const int embeddedMoves = movesRecorded();
            mx.detachBtn.onClick(); pump (2);
            const int detachedMoves = movesRecorded();
            mx.detachBtn.onClick(); pump (2);
            check (embeddedMoves == 1 && detachedMoves == 1 && song.mixer.instMacro[0][0].route[0].target == macro0,
                   "FX: a control moved - recorded once, embedded (" + juce::String (embeddedMoves) + ") and detached (" + juce::String (detachedMoves) + "); its MACRO route unchanged (s6.14)");
            // Cmd+Alt+A in the embedded editor: the host's own automation menu (the keys reach the app as from its window)
            if (auto* e = mxEd())
            {
                e->setWantsKeyboardFocus (true); e->grabKeyboardFocus(); pump (2);
                asTest (fxA)->tone->setValueNotifyingHost (0.4f); pump (6);   // (the last control moved)
                const bool handled = e->getPeer() != nullptr && e->getPeer()->handleKeyPress (juce::KeyPress ('a', juce::ModifierKeys::commandModifier | juce::ModifierKeys::altModifier, 0));
                pump (3);
                auto& cb = ed.getChoice();
                const bool menu = cb.isVisible();
                if (menu) cb.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
                check (handled && menu, "FX: Cmd+Alt+A typed in the embedded editor - the host's automation menu for the control last moved (s6.14)");
            }

            // ---- instruments: 3, 5, 16 - the editor at once, the right one when switching, notes play
            openSynth (2);
            const bool chosen = chooseTestInstrument (sp, "PRV SYNTH A");
            check (chosen && shownFor (spEd(), synthAt (2)) && inside (spEd(), sp.pluginEditorArea()) && sp.detachBtn.isVisible() && sp.knobsBtn.isVisible() && ! sp.learnK[0].isVisible(),
                   "INSTRUMENT: a plug-in instrument loaded - its own editor in its page at once; DETACH and KNOBS AND AUTO there; its knob rows folded (s6.3) (area "
                   + sp.pluginEditorArea().getBounds().toString() + ")");
            snap (mx, ed, out, "tb6_instrument_embedded_polar.png");
            // (the before image: the page as Test Build 4 draws it - the same code with the embedded editor switched off)
            sp.setEmbeddedEditor (false); pump (2);
            snap (mx, ed, out, "tb6_instrument_page_before_polar.png");
            sp.setEmbeddedEditor (true); pump (3);
            openSynth (3);
            chooseTestInstrument (sp, "PRV SYNTH B");
            auto* synA = synthAt (2); auto* synB = synthAt (3);
            check (shownFor (spEd(), synB) && std::abs ((double) spEd()->getWidth() / spEd()->getHeight() - 900.0 / 500.0) < 0.02,
                   "INSTRUMENT: a resizable instrument editor - made to fit, in proportion (" + juce::String (spEd() ? spEd()->getWidth() : 0) + " x " + juce::String (spEd() ? spEd()->getHeight() : 0) + ")");
            bool instSwitch = true;
            for (int n = 0; n < 6; ++n)
            {
                st.instrument = n % 2 == 0 ? 2 : 3; sp.tick(); pump (2);
                instSwitch = instSwitch && shownFor (spEd(), n % 2 == 0 ? synA : synB) && alive() - editors0 == 1;
            }
            check (instSwitch, "INSTRUMENT: switching between two plug-in instruments six times - each its own editor, one editor alive (s6.5)");
            st.instrument = 2; sp.tick(); pump (2);
            auto notes = [&]
            {
                const int before = asTest (synA)->notesOn.load();
                r.proc->withLock ([&] { r.proc->player.jamNoteOn (60, 2, 100); });
                play (4);
                r.proc->withLock ([&] { r.proc->player.jamNoteOff (60); });
                play (2);
                return asTest (synA)->notesOn.load() - before;
            };
            const int notesEmbedded = notes();
            sp.detachBtn.onClick(); pump (2);
            const bool instWindow = pluginWindowFor (synA) != nullptr && pluginWindowFor (synA)->isShowing() && spEd() == nullptr && sp.detachBtn.getButtonText() == "ATTACH";
            const int notesDetached = notes();
            snap (mx, ed, out, "tb6_instrument_detached_polar.png");
            sp.detachBtn.onClick(); pump (2);
            check (instWindow && shownFor (spEd(), synA) && notesEmbedded == 1 && notesDetached == 1,
                   "INSTRUMENT: DETACH - its own window; ATTACH - back in the page; a note plays the plug-in either way (s6.6, s6.16)");
            if (auto* tp = asTest (synA)) tp->marker = 777;
            bool instCycles = true;
            for (int n = 0; n < 10; ++n)
            {
                sp.detachBtn.onClick(); pump (1); play (1);
                instCycles = instCycles && pluginWindowFor (synA) != nullptr && spEd() == nullptr;
                sp.detachBtn.onClick(); pump (1); play (1);
                instCycles = instCycles && pluginWindowFor (synA) == nullptr && shownFor (spEd(), synA);
            }
            check (instCycles && synthAt (2) == synA && asTest (synA)->marker == 777, "INSTRUMENT: DETACH / ATTACH ten times - the same processor, its settings kept (s6.6, s6.13)");
            // the knob rows: shown in place of the editor; LEARN there shows the plug-in in its window
            sp.knobsBtn.onClick(); pump (2);
            const bool rows = sp.learnK[0].isVisible() && sp.learnA.isVisible() && spEd() == nullptr && ! sp.pluginEditorArea().isVisible();
            sp.learnKnob (0); pump (2);
            const bool learnWindow = pluginWindowFor (synA) != nullptr;
            asTest (synA)->tone->setValueNotifyingHost (0.9f); pump (3); sp.tick(); pump (2);
            check (rows && learnWindow && song.instruments[2].knobs[0].param == 1,
                   "INSTRUMENT: KNOBS AND AUTO - its rows in place of the editor; LEARN shows the plug-in in its window and learns the control moved (" + juce::String (song.instruments[2].knobs[0].param) + ")");
            sp.detachBtn.onClick(); pump (2);   // (ATTACH: the rows fold, the editor back)
            check (! sp.knobsOpen() && shownFor (spEd(), synA) && pluginWindowFor (synA) == nullptr, "INSTRUMENT: ATTACH - the editor back in the page, the knob rows folded");

            // ---- 18, 19: an instrument's editor and an effect's in the same session, switching between them
            openFx (2, 0);
            chooseTestEffect (mx, "PRV FX A"); pump (4);
            auto* fxI = fxAt (mx.effectSlot());
            mx.detachBtn.onClick(); pump (2);   // (the effect's in its window)
            bool both = true;
            for (int n = 0; n < 10; ++n)
            {
                ed.setView (V::Synth); pump (2);
                both = both && shownFor (spEd(), synA) && pluginWindowFor (fxI) != nullptr;
                ip.fxOnlyBtn.onClick(); pump (3);
                both = both && pluginWindowFor (fxI) != nullptr && spEd() == nullptr;
            }
            check (both && alive() - editors0 <= 2, "INSTRUMENT and FX: the instrument's editor in its page and its effect's in a window, switched between ten times (s6.18, s6.19)");
            mx.detachBtn.onClick(); pump (2);

            // ---- 15. the window resized: the editors keep their proportions inside the area; one too big is never cropped
            bool sizes = true;
            for (auto size : { juce::Point<int> { 1280, 800 }, juce::Point<int> { 2560, 1440 }, juce::Point<int> { 1440, 940 } })
            {
                ed.setSize (size.x, size.y); pump (6);
                sizes = sizes && (mxEd() == nullptr || inside (mxEd(), mx.pluginEditorArea()));
                ed.setView (V::Synth); pump (4);
                sizes = sizes && (spEd() == nullptr || inside (spEd(), sp.pluginEditorArea()));
                ip.fxOnlyBtn.onClick(); pump (4);
            }
            check (sizes, "the window resized (1280 x 800, 2560 x 1440, 1440 x 940): the editors inside their areas, in proportion (s6.15)");

            // ---- 11. another song while editors are detached
            openFx (0, 0);
            mx.detachBtn.onClick(); pump (2);
            openSynth (2); sp.detachBtn.onClick(); pump (2);
            auto newSongHeld = std::make_unique<prv::Song> (r.proc->song); auto& newSong = *newSongHeld;   // (the same plug-ins: the song as saved, loaded again; NEW-031: on the heap)
            r.proc->capturePluginStates();
            newSong = r.proc->song;
            r.proc->replaceSong (std::move (newSong)); ed.refreshAll(); pump (6);
            bool noWindows = true;
            for (int s = 0; s < prv::kTotalSlots; ++s) if (auto* f = fxAt (s)) noWindows = noWindows && pluginWindowFor (f) == nullptr;
            for (int i = 0; i < 4; ++i) if (auto* f = synthAt (i)) noWindows = noWindows && pluginWindowFor (f) == nullptr;
            const bool restoredInst = shownFor (spEd(), synthAt (2)) && ! sp.pluginEditorArea().isDetached (2);
            openFx (0, 0);
            check (noWindows && restoredInst && shownFor (mxEd(), fxAt (mx.effectSlot())) && ! mx.slotDetached (mx.effectSlot()),
                   "a song loaded while editors were detached: the old windows gone; its own plug-ins' editors in their pages as they open (s6.11)");
            // (the window leaves the screen as the app's does: its pages - and their editors - go before its native window)
        }
        // ---- 12. shutdown with editors embedded and detached: every editor goes before its plug-in, none is left
        {
            Rig r (22, 1440, 940);
            r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); r.ed->setVisible (true); pump (40);
            addTestPlugins (r.proc->pluginHost, { { "PRV FX A", false, 480, 220, false }, { "PRV SYNTH A", true, 560, 200, false } });
            auto& ed = *r.ed; auto& st = r.proc->editorState;
            st.instrument = 0; ed.refreshAll(); ed.instruments.fxOnlyBtn.onClick(); pump (4);
            chooseTestEffect (ed.mixer, "PRV FX A"); pump (3);
            ed.mixer.detachBtn.onClick(); pump (2);
            st.instrument = 2; ed.refreshAll(); ed.setView (PaulaProcessor::EditorState::View::Synth); pump (4);
            chooseTestInstrument (ed.synthPage, "PRV SYNTH A");
            const bool running = TestPluginCounters::editorsAlive.load() - editors0 == 2;
            r.ed.reset(); pump (3);
            const bool editorGone = TestPluginCounters::editorsAlive.load() == editors0;
            r.proc.reset(); pump (3);
            check (running && editorGone && TestPluginCounters::editorsAlive.load() == editors0 && TestPluginCounters::instancesAlive.load() == instances0,
                   "shut down with one editor detached and one embedded: both gone with the window, then every plug-in - nothing left (s6.12)");
        }
        check (TestPluginCounters::editorsAlive.load() == editors0 && TestPluginCounters::instancesAlive.load() == instances0,
               "at the end: no test editor and no test plug-in left alive (" + juce::String (TestPluginCounters::editorsAlive.load() - editors0) + ", "
               + juce::String (TestPluginCounters::instancesAlive.load() - instances0) + ")");
    }
    // ---- (Checkpoint 13 review, NEW-039) plug-in instruments that load only in the background (an AUv3's way), through the
    // effects' own background-load path: loading, settings, notes, replacement, cancellation, stale completions, failure,
    // another song, shutdown
    static void instrumentBackgroundLoad()
    {
        // (MOD-V4 C, M-9) the historical presentation (its editor in the page) - PW.4 and earlier builds, kept for traceability
        const juce::ScopedValueSetter<bool> historicalPresentation (prv::ui::PluginEditorArea::floatingOnly, false);
        const juce::ScopedValueSetter<bool> historicalLayout (prv::ui::modV4Default(), false);   // (M-5: and the layout it shipped with - no fixed dock)
        line ("TB8. INSTRUMENTS THAT LOAD IN THE BACKGROUND, AS AN AUV3 (NEW-039): the effects' path reused; replace, cancel, stale, fail, song, shutdown");
        using namespace prv_test;
        using V = PaulaProcessor::EditorState::View;
        const int instances0 = TestPluginCounters::instancesAlive.load();
        auto pick = [] (prv::ui::SynthPage& sp, const juce::String& name)   // (as a double-click in the list, without waiting)
        {
            sp.opened (true);   // (no message loop until it is picked: a background load can't finish in between)
            for (int i = 0; i < sp.choiceCount(); ++i) if (sp.rowText (i).containsIgnoreCase (name) && ! (name == "PRV SYNTH ASYNC" && sp.rowText (i).containsIgnoreCase ("FAIL"))) { sp.choose (i); return true; }
            return false;
        };
        {
            Rig r (22, 1440, 940);
            r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); r.ed->setVisible (true); pump (40);
            addTestPlugins (r.proc->pluginHost, { { "PRV SYNTH ASYNC", true, 560, 200, false, juce::Colour (0xff306050) },
                                                  { "PRV SYNTH A", true, 560, 200, false }, { "PRV SYNTH ASYNC FAIL", true, 400, 200, false } });
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& sp = ed.synthPage; auto& host = r.proc->pluginHost; auto& song = r.proc->song;
            auto synthAt = [&] (int i) -> juce::AudioPluginInstance* { auto* sy = r.proc->synthAt (i); return sy != nullptr ? &sy->instance() : nullptr; };
            auto key = [&] (int i) { return song.instruments[(size_t) i].pluginKey; };
            st.instrument = 2; ed.refreshAll(); ed.setView (V::Synth); pump (4);
            // in the background: nothing at first, it says LOADING; in by itself, its editor in the page, notes play it
            pick (sp, "PRV SYNTH ASYNC");
            const bool waiting = synthAt (2) == nullptr && host.lastError (key (2)) == "LOADING...";
            pump (40);
            auto* a = synthAt (2);
            int notes = 0;
            if (auto* tp = asTest (a))
            {
                const int n0 = tp->notesOn.load();
                r.proc->withLock ([&] { r.proc->player.jamNoteOn (60, 2, 100); }); r.play (4);
                r.proc->withLock ([&] { r.proc->player.jamNoteOff (60); }); r.play (2);
                notes = tp->notesOn.load() - n0;
            }
            check (waiting && a != nullptr && a->getName() == "PRV SYNTH ASYNC" && sp.pluginEditorArea().editor() != nullptr && notes == 1,
                   "an instrument that loads only in the background: LOADING at first; then in by itself, its editor in the page, a note plays it");
            // its settings: kept in the song and given to it again when it is loaded again in the background
            if (auto* tp = asTest (a)) { tp->marker = 99; *tp->gain = 0.3f; }
            r.proc->withLock ([&] { song.instruments[2].knobs[0] = prv::AutoTarget { prv::kAutoInstrumentBase + 2, 1, "PRV SYNTH ASYNC: TONE" }; });
            r.proc->capturePluginStates();
            const auto made0 = prv_test::TestPluginCounters::instancesMade.load();
            r.proc->reloadInstrumentPlugin (2);
            const bool reloading = synthAt (2) == nullptr;
            pump (40);
            auto* a2 = synthAt (2);
            if (std::getenv ("UI2_DEBUG")) std::printf ("DBG reload %d a2 %p made %d/%d marker %d gain %f knob %d\n", (int) reloading, (void*) a2, prv_test::TestPluginCounters::instancesMade.load(), made0, asTest (a2) ? asTest (a2)->marker : -1, asTest (a2) ? asTest (a2)->gain->get() : -1.0f, song.instruments[2].knobs[0].param);
            check (reloading && a2 != nullptr && prv_test::TestPluginCounters::instancesMade.load() == made0 + 1 && asTest (a2) != nullptr && asTest (a2)->marker == 99
                   && std::abs (asTest (a2)->gain->get() - 0.3f) < 1e-6f && song.instruments[2].knobs[0].param == 1,
                   "loaded again in the background: its settings from the song, its knob mapping unchanged");
            // replaced while loading: the newer choice wins, the older completion is dropped
            st.instrument = 3; ed.refreshAll(); sp.tick(); pump (2);
            const auto stale0 = host.staleAsyncLoads;
            pick (sp, "PRV SYNTH ASYNC");
            answerLoad (ed, 1);   // (PW.4 C06: if it had a sound - CLEAR SETTINGS & LOAD, as a plug-in load always was)
            pick (sp, "PRV SYNTH A");
            answerLoad (ed, 1);
            pump (40);
            ed.setView (V::Synth); pump (4);   // (an empty instrument's page had closed: as the user's LOAD, the instrument's page)
            if (std::getenv ("UI2_DEBUG")) std::printf ("DBG replace %s stale %u/%u ed %p vis %d show %d bounds %s place %d ep %d\n", synthAt (3) ? synthAt (3)->getName().toRawUTF8() : "-", host.staleAsyncLoads, stale0, (void*) sp.pluginEditorArea().editor(), (int) sp.pluginEditorArea().isVisible(), (int) sp.pluginEditorArea().isShowing(), sp.pluginEditorArea().getBounds().toString().toRawUTF8(), sp.pluginEditorArea().currentPlace(), (int) sp.editorPage());
            check (synthAt (3) != nullptr && synthAt (3)->getName() == "PRV SYNTH A" && host.staleAsyncLoads > stale0 && sp.pluginEditorArea().editor() != nullptr,
                   "replaced while it loads: the newer plug-in is the instrument; the older load is dropped when it finishes (stale)");
            // cancelled: back to a sample while it loads - nothing is kept of it
            st.instrument = 4; ed.refreshAll(); sp.tick(); pump (2);
            const auto stale1 = host.staleAsyncLoads;
            const int alive0 = TestPluginCounters::instancesAlive.load();
            pick (sp, "PRV SYNTH ASYNC");
            sp.sampleBtn.onClick();
            pump (40);
            check (! song.instruments[4].isPlugin() && synthAt (4) == nullptr && host.staleAsyncLoads > stale1 && TestPluginCounters::instancesAlive.load() == alive0,
                   "cancelled (BACK TO A SAMPLE while it loads): when it finishes it is let go at once - no instrument, no plug-in left alive");
            // a load that fails: said, silent, no retrying
            st.instrument = 5; ed.refreshAll(); ed.setView (V::Synth); pump (2);
            const int made1 = prv_test::TestPluginCounters::instancesMade.load();
            sp.opened (true); pump (2);
            for (int i = 0; i < sp.choiceCount(); ++i) if (sp.rowText (i).containsIgnoreCase ("FAIL")) { sp.choose (i); break; }
            pump (60);
            check (synthAt (5) == nullptr && host.lastError (key (5)).contains ("FAILED") && prv_test::TestPluginCounters::instancesMade.load() == made1,
                   "a background load that fails: the page says why (" + host.lastError (key (5)) + "); silent; not tried again and again");
            // another song while one loads: its completion is dropped
            st.instrument = 6; ed.refreshAll(); sp.tick(); pump (2);
            const auto stale2 = host.staleAsyncLoads;
            const int alive1 = TestPluginCounters::instancesAlive.load();
            pick (sp, "PRV SYNTH ASYNC");
            auto otherHeld = std::make_unique<prv::Song> (song); auto& other = *otherHeld; other.instruments[6] = prv::Instrument {};   // (NEW-031: on the heap)
            r.proc->replaceSong (std::move (other)); ed.refreshAll();
            pump (40);
            check (synthAt (6) == nullptr && host.staleAsyncLoads > stale2 && TestPluginCounters::instancesAlive.load() <= alive1,
                   "another song loaded while an instrument loads: the load is dropped when it finishes; nothing of it kept");
        }
        // shut down while one loads
        {
            Rig r (22, 1440, 940);
            r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); r.ed->setVisible (true); pump (40);
            addTestPlugins (r.proc->pluginHost, { { "PRV SYNTH ASYNC", true, 560, 200, false } });
            r.proc->editorState.instrument = 2; r.ed->refreshAll(); r.ed->setView (V::Synth); pump (3);
            pick (r.ed->synthPage, "PRV SYNTH ASYNC");
            r.ed.reset(); r.proc.reset();
            pump (40);
        }
        check (TestPluginCounters::instancesAlive.load() == instances0, "shut down while an instrument loads: nothing left, no crash (and at the end no test plug-in alive)");
    }
    // ---- (Checkpoint 13 review) the expanded editor view on the FX and instrument plug-in pages: more room for a hosted
    // editor, every control still reachable, the normal page exactly as it was when it is turned off
    static std::vector<std::pair<bool, juce::Rectangle<int>>> layoutOf (juce::Component& page)
    {
        std::vector<std::pair<bool, juce::Rectangle<int>>> v;
        for (auto* c : page.getChildren()) v.push_back ({ c->isVisible(), c->isVisible() ? c->getBounds() : juce::Rectangle<int>() });
        return v;
    }
    static void expandedEditorView (const juce::File& out)
    {
        // (MOD-V4 C, M-9) the historical presentation - embed / DETACH / ATTACH / EXPAND, PW.4 and earlier builds - kept for traceability: the
        // product is floating only (PluginEditorArea::floatingOnly); these checks run the earlier path on purpose
        const juce::ScopedValueSetter<bool> historicalPresentation (prv::ui::PluginEditorArea::floatingOnly, false);
        const juce::ScopedValueSetter<bool> historicalLayout (prv::ui::modV4Default(), false);   // (M-5: and the layout it shipped with - no fixed dock)
        line ("TB9. THE EXPANDED EDITOR VIEW (Checkpoint 13 review): more room for a plug-in's editor; every control reachable; the normal page unchanged");
        using namespace prv_test;
        using V = PaulaProcessor::EditorState::View;
        Rig r (22, 1440, 940);
        r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); r.ed->setVisible (true); pump (40);
        addTestPlugins (r.proc->pluginHost, { { "PRV FX A", false, 480, 220, false }, { "PRV FX MID", false, 760, 400, false, juce::Colour (0xff505030) },
                                              { "PRV SYNTH MID", true, 760, 440, false, juce::Colour (0xff305050) }, { "PRV SYNTH A", true, 560, 200, false } });
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& ip = ed.instruments; auto& mx = ed.mixer; auto& sp = ed.synthPage;
        auto& song = r.proc->song;
        auto inside = [] (juce::Component& c, juce::Component& page) { return c.isVisible() && page.getLocalBounds().contains (c.getBounds()); };
        // ---- FX
        st.instrument = 0; ed.refreshAll(); ip.fxOnlyBtn.onClick(); pump (4);
        // (Test Build 5 review, NEW-040 / NEW-041: one rule - in the page if it fits, else the expanded view by itself, else
        // its own window) the normal page measured with an editor that fits it, then one that only fits expanded
        chooseTestEffect (mx, "PRV FX A"); pump (4);
        const int slot = mx.effectSlot();
        auto& area = mx.pluginEditorArea();
        const auto normalArea = area.getBounds();
        const auto normalLayout = layoutOf (mx);
        const bool fitsNormally = area.editor() != nullptr && ! mx.editorExpanded() && mx.expandBtn.isVisible() && ! mx.expandBtn.getToggleState();
        const auto tries0 = area.expandTries;
        chooseTestEffect (mx, "PRV FX MID"); pump (6);
        auto* fxMid = &r.proc->pluginAt (slot)->instance();
        auto* eMid = area.editor();
        check (fitsNormally && normalArea.getHeight() < 400 && mx.editorExpanded() && mx.expandBtn.getToggleState() && area.expandTries > tries0
                   && eMid != nullptr && eMid->isVisible() && eMid->getWidth() == 760 && eMid->getHeight() == 400 && pluginWindowFor (fxMid) == nullptr && ! area.tooBig(),
               "FX (NEW-041): a 760 x 400 editor that doesn't fit the normal page (" + juce::String (normalArea.getWidth()) + " x " + juce::String (normalArea.getHeight())
               + "), just loaded - the expanded view by itself (EXPAND lit), the editor in it at its own size; no window");
        const auto bigArea = area.getBounds();
        bool kept = true;
        for (auto* c : std::initializer_list<juce::Component*> { &mx.fxTabBtn[0], &mx.fxTabBtn[1], &mx.fxTabBtn[2], &mx.detachBtn, &mx.expandBtn, &mx.bypassBtn, &mx.sigPathBtn })
            kept = kept && inside (*c, mx);
        for (int k = 0; k < prv::kInstMacros; ++k) kept = kept && inside (*mx.macroBar[k], mx) && inside (*mx.macroBtn[k], mx);
        bool folded = true;
        for (auto* c : std::initializer_list<juce::Component*> { &mx.effectBtn, &mx.presetBtn, &mx.pluginBtn, &mx.defaultsBtn, &mx.learnABtn, &mx.learnBBtn, &mx.modulateBtn, &mx.instSpectrum })
            folded = folded && ! c->isVisible();
        bool apart = true;
        for (auto* c : std::initializer_list<juce::Component*> { &mx.fxTabBtn[0], &mx.detachBtn, &mx.expandBtn, &mx.bypassBtn, &mx.sigPathBtn, mx.macroBar[0].get() })
            apart = apart && ! c->getBounds().intersects (bigArea);
        check (mx.expandBtn.getToggleState() && bigArea.getHeight() >= normalArea.getHeight() * 3 / 2 && kept && folded && apart,
               "FX EXPAND: the editor area " + juce::String (bigArea.getWidth()) + " x " + juce::String (bigArea.getHeight()) + " (from " + juce::String (normalArea.getHeight())
               + " high); slots, DETACH, EXPAND, BYPASS, the four MACROs and SIGNAL PATH stay, none over it; EFFECT / PRESETS / PLUG-IN, DEFAULTS, LEARN, MODULATE, spectrum folded");
        auto* e = area.editor();
        check (e != nullptr && e->getWidth() == 760 && e->getHeight() == 400 && area.getLocalBounds().contains (e->getBoundsInParent()),
               "FX EXPAND: the 760 x 400 editor now in the page at its own size, not stretched or cropped");
        snap (mx, ed, out, "tb9_fx_expanded_polar.png");
        const bool b0 = song.mixer.slot (slot).bypass;
        mx.bypassBtn.onClick(); pump (2);
        const bool bypassWorks = song.mixer.slot (slot).bypass != b0;
        mx.bypassBtn.onClick(); pump (2);
        mx.fxTabBtn[1].onClick(); pump (2);
        const bool keptOnSwitch = mx.expandBtn.getToggleState();
        ed.setView (V::Pattern); pump (2); ip.fxOnlyBtn.onClick(); pump (3); mx.fxTabBtn[0].onClick(); pump (3);
        check (bypassWorks && keptOnSwitch && mx.editorExpanded() && area.editor() != nullptr, "FX EXPAND: BYPASS works from its new place; the view stays expanded across slots and leaving the page");
        mx.expandBtn.onClick(); pump (6);
        check (layoutOf (mx) == normalLayout && area.getBounds() == normalArea, "FX: EXPAND off - every control of the page exactly where it was, shown as it was (normal layout unchanged)");
        auto* wMid = pluginWindowFor (fxMid);
        check (area.editor() == nullptr && area.tooBig() && mx.slotDetached (slot) && wMid != nullptr && wMid->isVisible() && mx.detachBtn.getButtonText() == "ATTACH"
                   && &r.proc->pluginAt (slot)->instance() == fxMid,
               "FX (NEW-041): ... and the editor that only fits expanded: in its own window, visible (never cropped, never out of reach); the page says why; the plug-in the same");
        mx.detachBtn.onClick(); pump (6);   // ATTACH: it fits the expanded view - the page expands by itself and takes it
        check (mx.editorExpanded() && area.editor() != nullptr && area.editor()->getWidth() == 760 && pluginWindowFor (fxMid) == nullptr && ! mx.slotDetached (slot)
                   && &r.proc->pluginAt (slot)->instance() == fxMid,
               "FX (NEW-041): ATTACH - back in the page by the expanded view (EXPAND lit again), at its own size; the plug-in the same");
        // ---- the instrument page
        // (the normal page measured with an instrument whose editor fits it: instrument 04)
        st.instrument = 3; ed.refreshAll(); ed.setView (V::Synth); pump (3);
        chooseTestInstrument (sp, "PRV SYNTH A");
        ed.setView (V::Synth); pump (4);
        auto& ia = sp.pluginEditorArea();
        const bool fitsI = ia.editor() != nullptr && ! sp.editorExpanded() && ! ia.tooBig();
        const auto normalI = ia.getBounds();
        const auto normalLayoutI = layoutOf (sp);
        // (EXPAND added in the title row's free room: every other key where Checkpoint 13 had it, none overlapping)
        bool spaced = inside (sp.expandBtn, sp) && sp.knobsBtn.getWidth() >= sp.changeBtn.getWidth();
        for (auto* c : std::initializer_list<juce::Component*> { &sp.backBtn, &sp.closeBtn, &sp.changeBtn, &sp.knobsBtn, &sp.detachBtn, &sp.onBtn })
            spaced = spaced && ! c->getBounds().intersects (sp.expandBtn.getBounds());
        check (spaced, "INSTRUMENT: EXPAND in the title row beside BACK; CHANGE PLUG-IN, KNOBS AND AUTO and DETACH keep their room");
        // (NEW-040, as Test Build 5 found it natively: a sample instrument made a plug-in instrument whose editor is too big
        // for the normal page) instrument 03: just loaded - the expanded view by itself, else its window; never left unseen
        st.instrument = 2; ed.refreshAll(); ed.setView (V::Synth); pump (3);
        const auto triesI0 = ia.expandTries;
        chooseTestInstrument (sp, "PRV SYNTH MID");
        ed.setView (V::Synth); pump (6);
        auto* synthMid = r.proc->synthAt (2) != nullptr ? &r.proc->synthAt (2)->instance() : nullptr;
        check (fitsI && normalI.getHeight() < 440 && synthMid != nullptr && sp.editorExpanded() && sp.expandBtn.getToggleState() && ia.expandTries > triesI0
                   && ia.editor() != nullptr && ia.editor()->isVisible() && ia.editor()->getWidth() == 760 && ia.editor()->getHeight() == 440
                   && pluginWindowFor (synthMid) == nullptr && ! ia.tooBig(),
               "INSTRUMENT (NEW-040): a 760 x 440 editor that doesn't fit the normal page (" + juce::String (normalI.getWidth()) + " x " + juce::String (normalI.getHeight())
               + "), just loaded into a sample instrument - the expanded view by itself (EXPAND lit), the editor in it at its own size; no window");
        const auto bigI2 = ia.getBounds();
        bool keptI = inside (sp.changeBtn, sp) && inside (sp.knobsBtn, sp) && inside (sp.onBtn, sp) && inside (sp.expandBtn, sp) && inside (sp.detachBtn, sp) && inside (sp.closeBtn, sp);
        bool foldedI = ! sp.outBox.isVisible() && ! sp.shapeBtn.isVisible() && ! sp.utility.isVisible() && ! sp.fxRow.isVisible() && ! sp.sampleBtn.isVisible();
        check (sp.editorExpanded() && bigI2.getHeight() >= normalI.getHeight() * 3 / 2 && keptI && foldedI && ia.editor() != nullptr && ia.editor()->getWidth() == 760,
               "INSTRUMENT EXPAND: the editor area " + juce::String (bigI2.getWidth()) + " x " + juce::String (bigI2.getHeight()) + " (from " + juce::String (normalI.getHeight())
               + " high): the 760 x 440 editor at its own size; CHANGE PLUG-IN, KNOBS AND AUTO, ON, EXPAND, DETACH, CLOSE stay; the rows under them folded");
        snap (mx, ed, out, "tb9_instrument_expanded_polar.png");
        const bool on0 = r.proc->player.instrumentIsOn (2);
        sp.onBtn.onClick(); pump (2);
        const bool onWorks = r.proc->player.instrumentIsOn (2) != on0;
        sp.onBtn.onClick(); pump (2);
        sp.knobsBtn.onClick(); pump (2);
        const bool rows = sp.learnK[0].isVisible() && inside (sp.learnK[3], sp) && inside (sp.learnB, sp);
        sp.knobsBtn.onClick(); pump (2);
        check (onWorks && rows && ia.editor() != nullptr, "INSTRUMENT EXPAND: ON works from beside EXPAND; KNOBS AND AUTO still shows every knob and TRACK AUTO row");
        sp.expandBtn.onClick(); pump (6);
        auto* wI = pluginWindowFor (synthMid);
        check (layoutOf (sp) == normalLayoutI && ia.getBounds() == normalI && ia.editor() == nullptr,
               "INSTRUMENT: EXPAND off - the page exactly as it was; the editor that only fits expanded is out of the page again");
        check (wI != nullptr && wI->isVisible() && ia.tooBig() && ia.isDetached (2) && sp.detachBtn.getButtonText() == "ATTACH" && r.proc->synthAt (2) != nullptr
                   && &r.proc->synthAt (2)->instance() == synthMid,
               "INSTRUMENT (NEW-041): ... in its own window, visible (never out of reach); the page says why; the plug-in the same");
        sp.detachBtn.onClick(); pump (6);   // ATTACH: it fits the expanded view
        check (sp.editorExpanded() && ia.editor() != nullptr && ia.editor()->getWidth() == 760 && pluginWindowFor (synthMid) == nullptr && ! ia.isDetached (2),
               "INSTRUMENT (NEW-041): ATTACH - back in the page by the expanded view (EXPAND lit again), at its own size");
        sp.setEditorExpanded (false); pump (4);
        if (auto* w = pluginWindowFor (synthMid)) { w->closeButtonPressed(); pump (3); }
    }
    // ---- (TB4 owner feedback, native validation) real hosted plug-ins through the app's own PluginHost: the VST3 test
    // plug-ins built with this tool, and on the Mac Apple's own Audio Units (AUDelay, DLSMusicDevice). Their editors are native
    // views; the checks read them as the platform has them (the Mac: the NSView in the app's window, the DETACHed window's
    // level, order, space and occlusion) and capture the windows as on the screen
    // the real plug-ins the native sections host: the VST3 test plug-ins built with this build (every platform) and, on the Mac, Apple's
    // AUDelay and DLS synth; each one missing says NOT RUN
    static std::vector<juce::PluginDescription> realTestPlugins()
    {
        std::vector<juce::PluginDescription> found;
        // (UI2_VST3_ROOT: another build's VST3 test plug-ins - the sanitizer build can't link them, so it hosts the normal
        // build's. Never set by the workflow)
        juce::String vst3Root (std::getenv ("UI2_VST3_ROOT") != nullptr ? std::getenv ("UI2_VST3_ROOT") : "");
       #ifdef PRV_TEST_VST3_ROOT
        if (vst3Root.isEmpty()) vst3Root = PRV_TEST_VST3_ROOT;
       #endif
        if (vst3Root.isNotEmpty())
        {
            juce::VST3PluginFormat vst3;
            for (auto* name : { "PRV Test FX", "PRV Test SYNTH" })
            {
                auto files = juce::File (vst3Root).findChildFiles (juce::File::findDirectories, true, juce::String (name) + ".vst3");
                juce::OwnedArray<juce::PluginDescription> d;
                if (! files.isEmpty()) vst3.findAllTypesForFile (d, files.getFirst().getFullPathName());
                if (d.isEmpty()) line ("  NOT RUN  the VST3 test plug-in " + juce::String (name) + " was not found under the build folder");
                for (auto* x : d) found.push_back (*x);
            }
        }
        else line ("  NOT RUN  built without the VST3 test plug-ins (PRV_TEST_VST3=OFF)");
       #if JUCE_MAC
        {
            juce::AudioUnitPluginFormat au;
            for (auto* id : { "AudioUnit:Effects/aufx,dely,appl", "AudioUnit:Synths/aumu,dls ,appl" })
            {
                juce::OwnedArray<juce::PluginDescription> d;
                au.findAllTypesForFile (d, id);
                if (d.isEmpty()) line ("  NOT RUN  Apple's Audio Unit " + juce::String (id) + " was not found");
                for (auto* x : d) found.push_back (*x);
            }
        }
       #endif
        return found;
    }
    // (owner, 24 Dec 2026: "ensure the native validation covers the new floating VST/AU presentation, parameter learning and automation
    // mapping, not just the historical embedded editor implementation") the product's own presentation (PluginEditorArea::floatingOnly) on the
    // real plug-ins: each editor in a window of its own at its own size, in front of the app; closed and reopened, the same processor with its
    // values; its parameters listed; LEARN from a control moved; MAP MODULATION by the parameter's ID, found again when renumbered, and the
    // modulation reaching the plug-in while playing; AUTOMATE: a lane by the ID, played into the plug-in
    static void nativeFloating (const juce::File& out)
    {
        line ("TB7F. REAL AU / VST3 PLUG-INS: THE FLOATING EDITOR (THE PRODUCT'S PRESENTATION), LEARN, MAPPING BY PARAMETER ID, AUTOMATION (M-9 / MOD-V4 C)");
        using V = PaulaProcessor::EditorState::View;
        if (! prv::ui::PluginEditorArea::floatingOnly) { check (false, "the product's presentation is floating only (PluginEditorArea::floatingOnly)"); return; }
        std::vector<juce::PluginDescription> found = realTestPlugins();
        if (found.empty()) { line ("  NOT RUN  no real AU / VST3 plug-in to host here"); return; }
        Rig r (22, 1440, 940);
        r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar | juce::ComponentPeer::windowIsResizable);
        r.ed->setVisible (true); prv_native::activateApp(); r.ed->toFront (true); pump (100);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& mx = ed.mixer; auto& sp = ed.synthPage;
        for (auto& d : found) pr.pluginHost.known.addType (d);
        auto tag = [] (const juce::PluginDescription& d) { return (d.pluginFormatName == "AudioUnit" ? juce::String ("AU ") : d.pluginFormatName + " ") + d.name; };
        auto windowOk = [&] (juce::DocumentWindow* w, juce::String& why)
        {
            if (w == nullptr) { why = "no window"; return false; }
            const auto ws = prv_native::pluginWindow (*w, ed);
            why = ws.known ? "visible " + juce::String ((int) ws.visible) + ", in front of the app " + juce::String ((int) ws.inFrontOfApp) + ", on the active space " + juce::String ((int) ws.onActiveSpace)
                           : "showing " + juce::String ((int) ws.visible);
            return ws.known ? ws.visible && ws.onActiveSpace && ws.inFrontOfApp : ws.visible;
        };
        auto capture = [&] (juce::Component& w, const juce::String& name)
        {
            if (out == juce::File()) return;
            if (prv_native::captureWindow (w, out.getChildFile (name))) line ("        (captured " + name + ")");
            else line ("        (" + name + ": not captured on this platform)");
        };
        int fxKey = 0, instrument = 2;
        for (auto& d : found)
        {
            const juce::String t = tag (d) + (d.isInstrument ? " (INSTRUMENT)" : " (FX)");
            const bool isFx = ! d.isInstrument;
            const juce::String fileTag = (d.pluginFormatName == "AudioUnit" ? juce::String ("au") : d.pluginFormatName.toLowerCase()) + (isFx ? "_fx" : "_instrument");
            juce::AudioPluginInstance* inst = nullptr;
            int target = -1, bankOf = -1;
            if (isFx)
            {
                st.instrument = 0; ed.setView (V::Pattern); ed.refreshAll(); ed.instruments.fxOnlyBtn.onClick(); pump (4);
                mx.fxTabBtn[fxKey].onClick(); pump (3);
                chooseTestEffect (mx, d.name);
                for (int n = 0; n < 40 && pr.pluginAt (mx.effectSlot()) == nullptr; ++n) pump (25);   // (an AUv3 loads in the background)
                pump (60);
                if (auto* pe = pr.pluginAt (mx.effectSlot())) inst = &pe->instance();
                target = mx.effectSlot(); bankOf = 0; ++fxKey;
            }
            else
            {
                st.instrument = instrument++; ed.refreshAll(); ed.setView (V::Synth); pump (4);
                chooseTestInstrument (sp, d.name); pump (60);
                if (auto* sy = pr.synthAt (st.instrument)) inst = &sy->instance();
                target = prv::kAutoInstrumentBase + st.instrument; bankOf = st.instrument;
            }
            if (inst == nullptr) { check (false, t + ": loaded (" + pr.pluginHost.lastError (prv::PluginHost::keyFor (d)) + ")"); continue; }
            auto& area = isFx ? mx.pluginEditorArea() : sp.pluginEditorArea();
            auto& openKey = isFx ? mx.detachBtn : sp.detachBtn;
            // 1. loaded: its editor in a window of its own at once - not in the page - at its own size, unscaled, in front of the app's window
            juce::String why;
            auto* w = pluginWindowFor (inst);
            auto* e = w != nullptr ? dynamic_cast<juce::AudioProcessorEditor*> (w->getContentComponent()) : nullptr;
            const bool known = d.name.startsWith ("PRV Test");
            const int wantW = d.name.containsIgnoreCase ("SYNTH") ? 620 : 460, wantH = d.name.containsIgnoreCase ("SYNTH") ? 300 : 200;
            const bool ownSize = e != nullptr && ! e->isTransformed() && w->getContentComponent()->getLocalBounds() == e->getLocalBounds()
                                 && (! known || (e->getWidth() == wantW && e->getHeight() == wantH));
            const auto v = e != nullptr ? prv_native::embeddedView (*e, ed) : prv_native::ViewState {};
           #if JUCE_MAC || JUCE_WINDOWS
            const bool nativeView = v.found && ! v.inAppWindow && v.shown;
           #else
            const bool nativeView = true;
            line ("  NOT JUDGED  " + t + ": the native view in its window (only the Mac and Windows report it)");
           #endif
            const bool floats = windowOk (w, why) && area.editor() == nullptr && nativeView;
            check (floats && ownSize, t + ": loaded - its editor at once in a window of its own, not in the page, in front of the app (" + why + ") " + juce::String (floats ? "yes" : "NO")
                   + "; at its own size, unscaled (" + (e != nullptr ? juce::String (e->getWidth()) + " x " + juce::String (e->getHeight()) + (e->isTransformed() ? ", transformed" : "") : juce::String ("no editor"))
                   + (known ? ", asked " + juce::String (wantW) + " x " + juce::String (wantH) : juce::String()) + ") " + (ownSize ? "yes" : "NO"));
            if (w != nullptr) capture (*w, "tb7f_" + fileTag + "_window.png");
            capture (ed, "tb7f_" + fileTag + "_page.png");
            // 2. closed by its own close key: the window gone, nothing in the page; reopened by OPEN PLUG-IN WINDOW: the same processor, its value kept
            const auto& ps = inst->getParameters();
            int k = -1;   // (the parameter used below: GAIN on the test plug-ins, else the last automatable one - not 0, so the index matters)
            for (int i = 0; i < ps.size() && k < 0; ++i) if (prv::PluginHost::parameterName (*inst, i).containsIgnoreCase ("GAIN")) k = i;
            for (int i = ps.size() - 1; i >= 0 && k < 0; --i) if (ps[i]->isAutomatable() && ! prv::PluginHost::parameterName (*inst, i).containsIgnoreCase ("BYPASS")) k = i;
            if (k >= 0) ps[k]->setValueNotifyingHost (0.37f);
            const float kept0 = k >= 0 ? ps[k]->getValue() : 0.0f;
            if (w != nullptr) w->closeButtonPressed();
            settle(); pump (60);
            const bool closed = pluginWindowFor (inst) == nullptr && area.editor() == nullptr;
            openKey.triggerClick(); settle(); pump (100);
            auto* instNow = isFx ? (pr.pluginAt (target) != nullptr ? &pr.pluginAt (target)->instance() : nullptr)
                                 : (pr.synthAt (st.instrument) != nullptr ? &pr.synthAt (st.instrument)->instance() : nullptr);
            juce::String why2;
            auto* w2 = pluginWindowFor (inst);
            const bool reopened = windowOk (w2, why2) && area.editor() == nullptr;
            const bool same = instNow == inst && (k < 0 || std::abs (ps[k]->getValue() - kept0) < 0.02f);
            check (closed && reopened && same, t + ": closed with its close key - no window, nothing in the page " + juce::String (closed ? "yes" : "NO") + "; OPEN PLUG-IN WINDOW: back (" + why2 + ") "
                   + (reopened ? "yes" : "NO") + "; the same processor, its value kept (" + (k >= 0 ? juce::String (ps[k]->getValue(), 3) + " / " + juce::String (kept0, 3) : juce::String ("no parameter")) + ") " + (same ? "yes" : "NO"));
            if (k < 0) { line ("  NOT RUN  " + t + ": LEARN / MAP / AUTOMATE - the plug-in has no automatable parameter"); if (w2 != nullptr) { w2->closeButtonPressed(); settle(); } continue; }
            const juce::String id = prv::PluginHost::parameterId (*inst, k), nm = prv::PluginHost::parameterName (*inst, k);
            // 3. its parameters in the page; LEARN picks the control moved in its window
            auto& pl = isFx ? mx.pluginParamList() : sp.pluginParamList();
            pl.refresh(); pump (3);
            const bool listed = pl.isVisible() && pl.target() == target && pl.shownNames().size() == ps.size() && pl.shownNames().contains (nm);
            pl.setLearn (true); pl.tickLearn();
            ps[k]->setValueNotifyingHost (ps[k]->getValue() > 0.5f ? 0.1f : 0.9f);   // (as a control turned in its window)
            pl.tickLearn();
            const juce::String learnSaid = ed.statusText;
            const bool learned = pl.selectedParameter() == k && learnSaid.contains ("LEARNED: " + nm);
            pl.setLearn (false);
            // 4. MAP MODULATION from its right-click: LFO 1 of the instrument's bank, the route naming the parameter by its ID; renumbered, found again;
            //    playing, the plug-in's parameter moves
            const auto savedHook = prv::ui::menuHook();
            juce::StringArray asked; std::function<void (int)> answer;
            prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked = names; answer = f; };
            const int u0 = pr.history.undoCount();
            for (auto& it : pl.rowMenuItems (k)) if (it.name.startsWith ("MAP MODULATION")) { it.action(); settle(); break; }
            for (int i = 0; i < asked.size(); ++i) if (asked[i].startsWith ("LFO 1")) { if (answer) answer (i); settle(); break; }
            prv::ui::menuHook() = savedHook;
            prv::ModRoute* rt = nullptr;
            if (auto* b = pr.song.instruments[(size_t) bankOf].bank.get())
                for (auto& q : b->src[0].route) if (q.valid() && q.target == target && q.paramId == id.toStdString()) rt = &q;
            const bool mapped = rt != nullptr && rt->param == k && ! rt->missing && pr.history.undoCount() == u0 + 1;
            bool refound = false;
            if (rt != nullptr)
            {
                pr.withLock ([&] { rt->param = k == 0 ? ps.size() + 3 : 0; });   // (as if the plug-in had renumbered its parameters)
                pr.resolveHostedRoutes();
                refound = rt->param == k && ! rt->missing;
            }
            float lo = 2.0f, hi = -1.0f;
            pr.withLock ([&] { pr.player.playSong (0, 0); });
            for (int b = 0; b < 200; ++b) { r.play (1); const float x = ps[k]->getValue(); lo = std::min (lo, x); hi = std::max (hi, x); }
            pr.withLock ([&] { pr.player.stop(); });
            const bool moves = mapped && hi - lo > 0.05f;
            check (listed && learned && mapped && refound && moves, t + ": its " + juce::String (ps.size()) + " parameters listed in the page " + juce::String (listed ? "yes" : "NO") + "; LEARN picked " + nm
                   + " moved in its window " + (learned ? "yes" : "NO (" + learnSaid + ")") + "; MAP MODULATION: LFO 1 by its ID \"" + id + "\", one undo step " + (mapped ? "yes" : "NO")
                   + "; renumbered, found again by it " + (refound ? "yes" : "NO") + "; playing, the plug-in's " + nm + " moves (" + juce::String (lo, 3) + " - " + juce::String (hi, 3) + ") " + (moves ? "yes" : "NO"));
            // 5. AUTOMATE: its lane by the parameter's ID, played into the plug-in (the route undone first, so the lane alone sets it)
            pr.history.undo(); ed.refreshAll(); pump (2);
            bool routeGone = true;
            if (auto* b = pr.song.instruments[(size_t) bankOf].bank.get()) for (auto& q : b->src[0].route) if (q.valid() && q.target == target && q.paramId == id.toStdString()) routeGone = false;
            bool offered = false;
            for (auto& it : pl.rowMenuItems (k)) if (it.name.startsWith ("AUTOMATE")) { it.action(); settle(); offered = st.showAutomation && ed.statusText.startsWith ("AUTOMATION: "); break; }
            pr.player.uiEnvBlock.store (0);
            pr.player.uiEnvPos.store (0.0f); const bool rec1 = ed.getAutomation().recordPoint (target, k, 0.7f, nm);
            pr.player.uiEnvPos.store (16.0f); const bool rec2 = ed.getAutomation().recordPoint (target, k, 0.7f, nm);
            ed.getAutomation().endRecordPass();
            pr.player.uiEnvBlock.store (-1); pr.player.uiEnvPos.store (-1.0f);
            const prv::AutoLane* ln = nullptr;
            for (auto& l : pr.song.blocks[0].lanes) if (l.target == target && l.param == k) ln = &l;
            const bool laneById = rec1 && rec2 && ln != nullptr && ln->paramId == id.toStdString() && ! ln->missing;
            ps[k]->setValueNotifyingHost (0.1f);
            pr.withLock ([&] { pr.player.playSong (0, 0); });
            r.play (30);
            pr.withLock ([&] { pr.player.stop(); });
            const float played = ps[k]->getValue();
            const bool reaches = laneById && std::abs (played - 0.7f) < 0.02f;
            check (routeGone && offered && laneById && reaches, t + ": AUTOMATE (the route undone first " + juce::String (routeGone ? "yes" : "NO") + ") opens its lane " + (offered ? "yes" : "NO")
                   + "; the lane recorded on " + nm + " carries its ID " + (laneById ? "yes" : "NO") + "; playing, the plug-in's " + nm + " follows it (" + juce::String (played, 3) + " for 0.700) " + (reaches ? "yes" : "NO"));
            if (auto* w3 = pluginWindowFor (inst)) { w3->closeButtonPressed(); settle(); }
            pr.withLock ([&] { for (auto& b : pr.song.blocks) b.lanes.clear(); });
            st.showAutomation = false; ed.refreshAll(); pump (3);
        }
    }
    static void nativeEditors (const juce::File& out)
    {
        // (MOD-V4 C, M-9) the historical presentation - embed / DETACH / ATTACH / EXPAND, PW.4 and earlier builds - kept for traceability: the
        // product is floating only (PluginEditorArea::floatingOnly); these checks run the earlier path on purpose
        const juce::ScopedValueSetter<bool> historicalPresentation (prv::ui::PluginEditorArea::floatingOnly, false);
        const juce::ScopedValueSetter<bool> historicalLayout (prv::ui::modV4Default(), false);   // (M-5: and the layout it shipped with - no fixed dock)
        line ("TB7. REAL AU / VST3 PLUG-INS: NATIVE EDITORS EMBEDDED AND DETACHED (TB4 owner feedback, NEW-037 / NEW-038 / PG-025)");
        using V = PaulaProcessor::EditorState::View;
        std::vector<juce::PluginDescription> found = realTestPlugins();
        if (found.empty()) { line ("  NOT RUN  no real AU / VST3 plug-in to host here"); return; }
        Rig r (22, 1440, 940);
        // (a window that can go full screen, as the app's)
        r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar | juce::ComponentPeer::windowIsResizable | juce::ComponentPeer::windowHasMaximiseButton);
        r.ed->setVisible (true); prv_native::activateApp(); r.ed->toFront (true); pump (100);
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& mx = ed.mixer; auto& sp = ed.synthPage;
        for (auto& d : found) r.proc->pluginHost.known.addType (d);
        auto tag = [] (const juce::PluginDescription& d) { return (d.pluginFormatName == "AudioUnit" ? juce::String ("AU ") : d.pluginFormatName + " ") + d.name; };
        auto file = [] (const juce::PluginDescription& d, const juce::String& what)
        { return "tb7_" + (d.pluginFormatName == "AudioUnit" ? juce::String ("au") : d.pluginFormatName.toLowerCase()) + "_" + what + ".png"; };
        auto capture = [&] (juce::Component& w, const juce::String& name)
        {
            if (out == juce::File()) return;
            if (prv_native::captureWindow (w, out.getChildFile (name))) line ("        (captured " + name + ")");
            else line ("        (" + name + ": not captured on this platform)");
        };
        auto viewText = [] (const prv_native::ViewState& v)
        { return v.found ? v.kind + " " + juce::String (v.w) + " x " + juce::String (v.h) + (v.inAppWindow ? " in the app's window" : " NOT in the app's window") + (v.shown ? ", shown" : ", HIDDEN")
                         : juce::String ("no native view"); };
        auto windowOk = [&] (juce::DocumentWindow* w, juce::String& why)
        {
            if (w == nullptr) { why = "no window"; return false; }
            const auto ws = prv_native::pluginWindow (*w, ed);
            why = ws.known ? "visible " + juce::String ((int) ws.visible) + ", on the active space " + juce::String ((int) ws.onActiveSpace) + ", unobscured " + juce::String ((int) ws.unobscured)
                             + " (the app's window " + juce::String ((int) ws.appUnobscured) + "), in front of the app " + juce::String ((int) ws.inFrontOfApp)
                             + " (level " + juce::String (ws.level) + " / app " + juce::String (ws.appLevel) + ")"
                           : "showing " + juce::String ((int) ws.visible);
            if (ws.known && ! ws.appUnobscured) why << " - the screen isn't shown (occlusion not judged)";
            return ws.known ? ws.visible && ws.onActiveSpace && ws.inFrontOfApp && (ws.unobscured || ! ws.appUnobscured) : ws.visible;
        };
        int fxSlotKey = 0, instrument = 2;
        for (auto& d : found)
        {
            const juce::String t = tag (d);
            const bool isFx = ! d.isInstrument;
            prv::ui::PluginEditorArea& area = isFx ? mx.pluginEditorArea() : sp.pluginEditorArea();
            juce::AudioPluginInstance* inst = nullptr;
            // (each plug-in from the page's normal view: the expanded one is then the page's own choice - NEW-040 / NEW-041)
            if (isFx) mx.setEditorExpanded (false); else sp.setEditorExpanded (false);
            if (isFx)
            {
                st.instrument = 0; ed.refreshAll(); ed.instruments.fxOnlyBtn.onClick(); pump (4);
                mx.fxTabBtn[fxSlotKey].onClick(); pump (3);
                chooseTestEffect (mx, d.name);
                for (int n = 0; n < 40 && r.proc->pluginAt (mx.effectSlot()) == nullptr; ++n) pump (25);   // (an AUv3 loads in the background)
                pump (60);
                if (auto* pe = r.proc->pluginAt (mx.effectSlot())) inst = &pe->instance();
                ++fxSlotKey;
            }
            else
            {
                st.instrument = instrument++; ed.refreshAll(); ed.setView (V::Synth); pump (4);
                chooseTestInstrument (sp, d.name); pump (60);
                if (auto* sy = r.proc->synthAt (st.instrument)) inst = &sy->instance();
            }
            if (inst == nullptr) { check (false, t + ": loaded (" + r.proc->pluginHost.lastError (prv::PluginHost::keyFor (d)) + ")"); continue; }
            // the one rule (Test Build 5 review): in the page if it fits; else the expanded view by itself; still too big,
            // its own window - visible, in front of the app's - and the page says why. Never unseen, cropped or stretched
            const bool big = area.tooBig();
            const bool placeDetached = isFx ? mx.slotDetached (mx.effectSlot()) : area.isDetached (st.instrument);
            const bool expandedBy = isFx ? mx.editorExpanded() : sp.editorExpanded();
            auto* e = area.editor();
            const auto v = e != nullptr ? prv_native::embeddedView (*e, ed) : prv_native::ViewState {};
            juce::String why0;
            const bool inWindow0 = big && placeDetached && ! expandedBy && windowOk (pluginWindowFor (inst), why0);
            const bool embedded0 = e != nullptr && e->isVisible() && v.found && v.inAppWindow && v.shown && v.w > 0 && v.h > 0
                                   && area.getLocalBounds().contains (e->getBoundsInParent()) && e->getTransform().isIdentity() && ! big;
            check (embedded0 || inWindow0,
                   t + (isFx ? " (FX)" : " (INSTRUMENT)") + ": loaded - its native editor at once: "
                   + (big ? "too big for the page even expanded: in its own window, " + why0
                          : (expandedBy ? juce::String ("in the expanded view, ") : juce::String ("in the page, ")) + viewText (v)));
            capture (ed, file (d, isFx ? "fx_embedded" : "instrument_embedded"));
            // DETACH: a window of its own, in front of the app's, on the screen
            if (! (isFx ? mx.slotDetached (mx.effectSlot()) : area.isDetached (st.instrument)))
            {
                if (isFx) mx.detachBtn.onClick(); else sp.detachBtn.onClick();
            }
            pump (150);
            juce::String why;
            auto* w = pluginWindowFor (inst);
            check (windowOk (w, why) && area.editor() == nullptr, t + ": DETACH - its native editor in a window of its own, in front of the app's window: " + why);
            if (w != nullptr) capture (*w, file (d, isFx ? "fx_detached_window" : "instrument_detached_window"));
            capture (ed, file (d, isFx ? "fx_detached_page" : "instrument_detached_page"));
            // ATTACH: back in the page (unless it is too big for it)
            if (isFx) mx.detachBtn.onClick(); else sp.detachBtn.onClick();
            pump (150);
            // ATTACH (NEW-041): back in the page - the expanded view if need be; too big even expanded: its window stays,
            // visible, and the page says why. The plug-in itself is the same one throughout
            const auto v2 = area.editor() != nullptr ? prv_native::embeddedView (*area.editor(), ed) : prv_native::ViewState {};
            juce::String why2;
            auto* instNow = isFx ? (r.proc->pluginAt (mx.effectSlot()) != nullptr ? &r.proc->pluginAt (mx.effectSlot())->instance() : nullptr)
                                 : (r.proc->synthAt (st.instrument) != nullptr ? &r.proc->synthAt (st.instrument)->instance() : nullptr);
            const bool attached = instNow == inst
                && (big ? windowOk (pluginWindowFor (inst), why2) && area.tooBig() && area.editor() == nullptr
                            && (isFx ? mx.slotDetached (mx.effectSlot()) && mx.detachBtn.getButtonText() == "ATTACH" : area.isDetached (st.instrument) && sp.detachBtn.getButtonText() == "ATTACH")
                        : pluginWindowFor (inst) == nullptr && v2.found && v2.inAppWindow && v2.shown && area.editor()->isVisible());
            check (attached,
                   t + ": ATTACH - " + (big ? "too big even expanded: its window stays, the page says why: " + why2 : "back in the page: " + viewText (v2)));
            // DETACH, its window closed with its close key: back in the page
            if (! big)
            {
                if (isFx) mx.detachBtn.onClick(); else sp.detachBtn.onClick();
                pump (100);
                if (auto* w2 = pluginWindowFor (inst)) w2->closeButtonPressed();
                pump (150);
                const auto v3 = area.editor() != nullptr ? prv_native::embeddedView (*area.editor(), ed) : prv_native::ViewState {};
                check (pluginWindowFor (inst) == nullptr && v3.found && v3.inAppWindow && v3.shown, t + ": its window closed - the native editor back in the page: " + viewText (v3));
            }
        }
        // ---- (Checkpoint 13 review) the DETACHed window: over the app's window wherever that is, another display, app
        // switching, keyboard focus, full screen
        const juce::PluginDescription* fxd = nullptr;
        for (auto& d : found) if (! d.isInstrument) { fxd = &d; break; }
        if (fxd == nullptr) { line ("  NOT RUN  window behaviour: no real effect plug-in here"); return; }
        const juce::String t = tag (*fxd);
        st.instrument = 1; ed.refreshAll(); ed.instruments.fxOnlyBtn.onClick(); pump (4); mx.fxTabBtn[0].onClick(); pump (3);
        chooseTestEffect (mx, fxd->name);
        for (int n = 0; n < 40 && r.proc->pluginAt (mx.effectSlot()) == nullptr; ++n) pump (25);
        pump (60);
        auto* fxi = r.proc->pluginAt (mx.effectSlot()) != nullptr ? &r.proc->pluginAt (mx.effectSlot())->instance() : nullptr;
        if (fxi == nullptr) { check (false, t + ": loaded for the window checks"); return; }
        auto detach = [&] (bool on) { if (mx.slotDetached (mx.effectSlot()) != on) mx.detachBtn.onClick(); pump (300); };
        detach (false);
        auto& displays = juce::Desktop::getInstance().getDisplays();
        const auto* home = displays.getDisplayForRect (ed.getScreenBounds());
        const auto area = home != nullptr ? home->userArea : juce::Rectangle<int> (0, 0, 1920, 1080);
        // over the app's window, moved off the middle of its screen
        ed.setTopLeftPosition (area.getX() + area.getWidth() / 8, area.getY() + area.getHeight() / 10); pump (300);
        detach (true);
        auto* w = pluginWindowFor (fxi);
        const auto app = ed.getScreenBounds();
        check (w != nullptr && app.contains (w->getScreenBounds().getCentre()) && displays.getDisplayForRect (w->getScreenBounds()) == displays.getDisplayForRect (app),
               t + ": DETACH with the app's window moved - its window opens over the app's window (centre " + (w ? w->getScreenBounds().getCentre().toString() : juce::String ("-"))
               + " in " + app.toString() + "), on the same screen");
        // keyboard focus
        const bool active = prv_native::appIsActive();
        if (active && w != nullptr) check (prv_native::hasKeyFocus (*w), t + ": DETACH - its window has the keyboard"
                                           + (prv_native::hasKeyFocus (*w) || prv_native::focusState (ed).isEmpty() ? juce::String() : " [" + prv_native::focusState (ed) + "]"));
        else line ("  NOT JUDGED  keyboard focus: this process is not the active app here");
        // (NEW-043) where the focus is before ATTACH, as the system has it (Windows): the state line below is read against it
        if (prv_native::focusState (ed).isNotEmpty()) line ("        (NEW-043 before ATTACH: " + prv_native::focusState (ed) + ")");
        // another app brought forward, then this one again
        if (w != nullptr && prv_native::switchToOtherApp())
        {
            pump (1200);
            const bool away = ! prv_native::appIsActive();
            const bool kept = pluginWindowFor (fxi) != nullptr && pluginWindowFor (fxi)->isVisible();
            prv_native::activateApp(); pump (1200);
            juce::String why;
            const bool ok = windowOk (pluginWindowFor (fxi), why);
            check (kept && ok, t + ": another app brought forward" + (away ? juce::String() : juce::String (" (this app stayed active)")) + " and back - the plug-in window still there, in front of the app's: " + why);
        }
        else line ("  NOT RUN  app switching: not on this platform (the Mac's runner, and the owner's checklist)");
        detach (false);
        if (prv_native::appIsActive())
        {
            const bool ok = prv_native::hasKeyFocus (ed);
            juce::String why;
            if (! ok)
            {
                auto* f = juce::Component::getCurrentlyFocusedComponent();
                why = " [NEW-043 state: focused component " + (f == nullptr ? juce::String ("none") : juce::String (typeid (*f).name()) + (f->getTopLevelComponent() == &ed ? " in the app's window" : " in another window"))
                    + ", app's window " + (ed.getPeer() != nullptr && ed.getPeer()->isFocused() ? "focused" : "not focused")
                    + (prv_native::focusState (ed).isNotEmpty() ? "; " + prv_native::focusState (ed) : juce::String()) + "]";
                why += lateAnswer ([&] { return prv_native::hasKeyFocus (ed); });   // (waits: the line after it is the state then)
                if (prv_native::focusState (ed).isNotEmpty()) why += " [then: " + prv_native::focusState (ed) + "]";
            }
            check (ok, t + ": ATTACH - the app's window has the keyboard again" + why);
        }
        // another display
        if (displays.displays.size() > 1)
        {
            const auto& other = displays.displays.getReference (displays.displays.getReference (0).userArea == area ? 1 : 0).userArea;
            ed.setTopLeftPosition (other.getX() + 20, other.getY() + 20); pump (300);
            detach (true);
            auto* w2 = pluginWindowFor (fxi);
            check (w2 != nullptr && other.contains (w2->getScreenBounds().getCentre()), t + ": the app's window on another display - DETACH opens its window on that display");
            detach (false);
            ed.setTopLeftPosition (area.getX() + 20, area.getY() + 20); pump (300);
        }
        else line ("  NOT RUN  another display: only one display here (the owner's checklist)");
        // full screen
        if (prv_native::setFullScreen (ed, true))
        {
            for (int n = 0; n < 60 && ! prv_native::isFullScreen (ed); ++n) pump (100);
            if (prv_native::isFullScreen (ed))
            {
                pump (800);
                detach (true); pump (500);
                juce::String why;
                auto* w3 = pluginWindowFor (fxi);
                check (windowOk (w3, why), t + ": the app in full screen - DETACH opens its window over it, on the same space: " + why);
                if (w3 != nullptr) capture (*w3, file (*fxd, "fx_detached_window_fullscreen"));
                capture (ed, file (*fxd, "fx_fullscreen_page"));
                detach (false);
                check (pluginWindowFor (fxi) == nullptr && mx.pluginEditorArea().editor() != nullptr, t + ": the app in full screen - ATTACH brings it back into the page");
            }
            else line ("  NOT RUN  full screen: the window could not enter full screen here");
            prv_native::setFullScreen (ed, false);
            for (int n = 0; n < 60 && prv_native::isFullScreen (ed); ++n) pump (100);
        }
        else line ("  NOT RUN  full screen: not on this platform (the Mac's runner, and the owner's checklist)");
        // (the window leaves the screen as the app's does: its pages - and their editors - go before its native window)
    }
    // ---- Beta 3.1 Test Build 4: Feature Update 5 (PG-022b), POLAR illuminated keys and modular section borders
    static void polarGlow (const juce::File& out)
    {
        line ("TB3. POLAR ILLUMINATED KEYS AND SECTION BORDERS (Feature Update 5): states, contrast, focus apart from selection, outlined actions, screenshots");
        namespace M = prv::ui::modern;
        auto lum = [] (juce::Colour c) { auto f = [] (float v) { return v <= 0.03928f ? v / 12.92f : std::pow ((v + 0.055f) / 1.055f, 2.4f); };
                                         return 0.2126f * f (c.getFloatRed()) + 0.7152f * f (c.getFloatGreen()) + 0.0722f * f (c.getFloatBlue()); };
        auto contrast = [&] (juce::Colour a, juce::Colour b) { const float x = lum (a), y = lum (b); return (std::max (x, y) + 0.05f) / (std::min (x, y) + 0.05f); };
        for (int skin : { 22 })
        {
            Rig r (skin);
            auto& ed = *r.ed;
            const auto& t = M::live();
            check (t.polar() && t.onRim == juce::Colour (0xff00d6ff) && t.recRim == juce::Colour (0xffff3b3b), "POLAR's tokens: selected cyan #00D6FF, REC red #FF3B3B");
            const auto onMid = t.onTop.interpolatedWith (t.onFoot, 0.5f);
            check (contrast (t.text, t.keyMid) >= 7.0f && contrast (juce::Colour (0xffe6f4ff), onMid) >= 7.0f && contrast (t.disabledText, t.keyMid) >= 1.8f,
                   "label contrast: normal " + juce::String (contrast (t.text, t.keyMid), 1) + ":1, selected " + juce::String (contrast (juce::Colour (0xffe6f4ff), onMid), 1)
                   + ":1 (both >= 7), disabled " + juce::String (contrast (t.disabledText, t.keyMid), 1) + ":1 (muted, still legible)");
            // the state sheet: each state drawn by the app's own key painter, in a module, then read back
            const float sc = t.scale;
            const int kw = (int) (150 * sc), kh = (int) (40 * sc), pad = (int) (24 * sc);
            struct S { const char* name; bool on; M::KeyKind kind; M::State st; };
            M::State normal; M::State hover; hover.hover = true; M::State pressed; pressed.pressed = true; M::State off; off.enabled = false; M::State focus; focus.focus = true;
            const std::vector<S> states { { "NORMAL", false, M::KeyKind::Normal, normal }, { "HOVER", false, M::KeyKind::Normal, hover },
                { "PRESSED", false, M::KeyKind::Normal, pressed }, { "SELECTED", true, M::KeyKind::Normal, normal }, { "ENABLED", true, M::KeyKind::Secondary, normal },
                { "REC", true, M::KeyKind::Record, normal }, { "DISABLED", false, M::KeyKind::Normal, off }, { "FOCUS", false, M::KeyKind::Normal, focus },
                { "DETACH", false, M::KeyKind::Outline, normal }, { "2: EMPTY", false, M::KeyKind::Normal, normal } };
            const int cols = 5, rows = 2;
            juce::Image img (juce::Image::ARGB, pad * 2 + cols * (kw + pad), pad * 3 + rows * (kh + pad) + (int) (30 * sc), true);
            std::vector<juce::Rectangle<float>> where;
            {
                juce::Graphics g (img);
                M::paint::window (g, img.getBounds().toFloat(), t);
                const auto inner = M::paint::plate (g, img.getBounds().toFloat().reduced ((float) pad * 0.5f), t, "BUTTON STATES");
                for (size_t i = 0; i < states.size(); ++i)
                {
                    const int c = (int) i % cols, rr = (int) i / cols;
                    const juce::Rectangle<float> b (inner.getX() + (float) (c * (kw + pad)), inner.getY() + (float) (rr * (kh + pad)) + pad * 0.5f, (float) kw, (float) kh);
                    M::paint::key (g, b, t, states[i].name, states[i].on, states[i].kind, states[i].st);
                    where.push_back (b);
                }
            }
            if (out != juce::File()) { juce::FileOutputStream os (out.getChildFile ("tb4_fu5_button_states_polar.png")); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os); }
            // read back: the outline at each key's left edge, middle height (1 px inside the edge)
            // (the outline is drawn over the shape's edge: its pixel is the one just left of the key's x)
            auto edgeAt = [&] (int i) { const auto b = where[(size_t) i]; return img.getPixelAt ((int) b.getX() - 1, (int) b.getCentreY()); };
            auto haloAt = [&] (int i) { const auto b = where[(size_t) i]; return img.getPixelAt ((int) b.getX() - (int) (5 * sc), (int) b.getCentreY()); };
            auto cyanish = [] (juce::Colour c) { return c.getBlue() > 150 && c.getGreen() > 120 && c.getRed() < 120; };
            const auto bg = haloAt (0);   // (NORMAL, same row as SELECTED: no glow there)
            check (cyanish (edgeAt (3)) && ! cyanish (edgeAt (0)) && ! cyanish (edgeAt (6)), "SELECTED has the cyan outline; NORMAL and DISABLED don't");
            check (haloAt (3).getBlue() > bg.getBlue() + 8 && std::abs ((int) haloAt (6).getBlue() - (int) haloAt (9).getBlue()) <= 3, "SELECTED glows outside its edge; DISABLED has no glow (as the empty slot beside it)");
            check (edgeAt (1).getBlue() > edgeAt (0).getBlue() + 15 && ! (haloAt (1).getBlue() > haloAt (3).getBlue()), "HOVER: a lighter outline than NORMAL, a weaker glow than SELECTED");
            const auto ring = img.getPixelAt ((int) where[7].getX() - (int) std::ceil (2.5f * sc), (int) where[7].getCentreY());
            check (ring.getRed() > 150 && ring.getGreen() > 150 && ring.getBlue() > 150, "FOCUS: an ice-white ring outside the key, apart from the cyan selection");
            check (edgeAt (5).getRed() > 180 && edgeAt (5).getBlue() < 120, "REC keeps its red outline");
            const auto mid = [&] (int i) { const auto b = where[(size_t) i]; return img.getPixelAt ((int) b.getCentreX(), (int) (b.getY() + b.getHeight() * 0.2f)); };
            check (cyanish (edgeAt (8)) && mid (8).getBlue() < mid (3).getBlue(), "DETACH: a cyan outline, no selected face");
            check (mid (2).getBrightness() < mid (0).getBrightness(), "PRESSED is darker than NORMAL");
            // real screens: the main window, a selected list row, the TABLE BANK, the AUTOMATION panel and the mixer
            auto shot = [&] (const juce::String& n) { if (out == juce::File()) return; auto im = ed.createComponentSnapshot (ed.getLocalBounds()); juce::FileOutputStream os (out.getChildFile (n)); os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (im, os); };
            auto& st = r.proc->editorState;
            st.showAutomation = true; ed.refreshAll(); ed.resized(); pump (4);
            shot ("tb4_fu5_main_polar.png");
            ed.instruments.eqOnlyBtn.onClick(); pump (4);
            ed.timerCallback(); pump (2);
            check (ed.instruments.eqOnlyBtn.getToggleState() && ! ed.instruments.fxOnlyBtn.getToggleState(), "EQ lit while the EQ page is up (FX not)");
            shot ("tb4_fu5_eq_polar.png");
            r.proc->withLock ([&] { r.proc->song.mixer.inst[0][0].type = prv::FxType::Reverb; }); r.proc->updateMixerEffects();
            ed.instruments.fxOnlyBtn.onClick(); pump (4); ed.timerCallback(); pump (2);
            check (ed.instruments.fxOnlyBtn.getToggleState() && ! ed.instruments.eqOnlyBtn.getToggleState(), "FX lit while the FX page is up (EQ not)");
            shot ("tb4_fu5_fx_polar.png");
            ed.tableNavBtn.onClick(); pump (4); ed.tablePage.setBankView (true); ed.tablePage.addBankTable(); pump (3);
            shot ("tb4_fu5_table_bank_polar.png");
            ed.tablePage.showHelp (true); pump (3); shot ("tb4_fu5_table_help_polar.png"); ed.tablePage.showHelp (false);
            ed.mixerBtn.triggerClick(); pump (4); shot ("tb4_fu5_mixer_polar.png");
            const auto keyB = ed.instruments.eqOnlyBtn.getBounds();
            ed.instruments.eqOnlyBtn.setToggleState (true, juce::dontSendNotification); ed.instruments.resized();
            check (ed.instruments.eqOnlyBtn.getBounds() == keyB, "a lit key keeps its place and size (hit area unchanged)");
        }
        for (int skin : { 21, 1 })
        {
            Rig r (skin);
            const auto& t = M::live();
            check (! t.polar() || skin == 22, "skin " + juce::String (skin) + ": not POLAR - its own keys, untouched by Feature Update 5");
        }
    }
    // ---------------------------------------------------------------- MF: the POLAR Mac feedback (14 Dec 2026, MF-001..MF-006)
    static void snapTo (juce::Component& c, const juce::File& out, const juce::String& name)
    {
        auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
        auto f = out.getChildFile (name); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    // MF-003: SONG / BLOCK lit (LOOP's glow and outline) from the player's published mode - a click, a key, the player itself
    static void macPlayKeys (const juce::File& out)
    {
        line ("MF-003. BLOCK / SONG ILLUMINATION: from the actual playback mode (mouse, keyboard, the player), never both, LOOP independent; POLAR only");
        using M = prv::Player::Mode;
        Rig r (22);
        auto& ed = *r.ed; auto& pl = r.proc->player; auto& st = r.proc->editorState;
        auto lit = [&] { ed.refreshMeters(); return std::make_pair (ed.playSongBtn.getToggleState(), ed.playBlockBtn.getToggleState()); };
        check (ed.isPolarR2() && ! lit().first && ! lit().second, "stopped: neither SONG nor BLOCK lit");
        check ((int) ed.playSongBtn.getProperties()["prvKind"] == (int) prv::ui::modern::KeyKind::Secondary
               && (int) ed.playBlockBtn.getProperties()["prvKind"] == (int) ed.loopBtn.getProperties()["prvKind"],
               "SONG and BLOCK are drawn as LOOP is (the same key kind: its glow and outline when lit)");
        ed.clickPlay (true);
        auto l = lit();
        check (pl.getMode() == M::Song && l.first && ! l.second, "> SONG clicked: SONG lit, BLOCK not");
        ed.clickPlay (false);
        l = lit();
        check (pl.getMode() == M::Block && ! l.first && l.second, "> BLOCK clicked while the song plays: BLOCK lit, SONG not (never both)");
        ed.stopBtn.onClick(); l = lit();
        check (! pl.isPlaying() && ! l.first && ! l.second, "STOP: neither lit");
        // the keyboard: SPACE plays the block, SHIFT+SPACE the song, again stops
        st.view = PaulaProcessor::EditorState::View::Pattern; ed.refreshAll();
        ed.pattern.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey)); l = lit();
        check (pl.getMode() == M::Block && l.second && ! l.first, "SPACE (keyboard): BLOCK lit");
        ed.pattern.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey)); l = lit();
        check (! pl.isPlaying() && ! l.first && ! l.second, "SPACE again stops: neither lit");
        ed.pattern.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey, juce::ModifierKeys::shiftModifier, 0)); l = lit();
        check (pl.getMode() == M::Song && l.first && ! l.second, "SHIFT+SPACE (keyboard): SONG lit");
        // the player changed by something else (as MIDI or the song's own end): the keys follow it, not the last click
        r.proc->withLock ([&] { pl.stop(); pl.playBlock (1, 0); }); l = lit();
        check (l.second && ! l.first, "the player switched to a block without a click: BLOCK lit");
        r.proc->withLock ([&] { pl.playSong (0, 0); pl.cueBlock (2); }); r.play (800); l = lit();
        check (pl.getMode() == M::Block && l.second && ! l.first, "a cued block took over from the song (the player went to BLOCK mode by itself): BLOCK lit, SONG not");
        // LOOP stays its own: on with or without playback, never changing SONG / BLOCK
        st.loopBlock = pl.uiBlock.load(); st.loopFrom = 0; st.loopTo = 15;   // (a loop marked: LOOP needs one)
        ed.loopBtn.setToggleState (true, juce::sendNotification); l = lit();
        check (ed.loopBtn.getToggleState() && st.loopOn && l.second && ! l.first, "LOOP on while BLOCK plays: both lit, independently");
        ed.stopBtn.onClick(); l = lit();
        check (ed.loopBtn.getToggleState() && ! l.first && ! l.second, "STOP: LOOP stays on, SONG / BLOCK go out");
        ed.loopBtn.setToggleState (false, juce::sendNotification);
        // stop and start again
        ed.clickPlay (true); ed.stopBtn.onClick(); ed.clickPlay (true); l = lit();
        check (l.first && ! l.second, "stop and restart: SONG lit again");
        snapTo (ed, out, "mf003_song_lit.png");
        ed.clickPlay (false); lit(); snapTo (ed, out, "mf003_block_lit.png");
        ed.stopBtn.onClick(); lit();
        // another skin: never lit (POLAR-first: other skins as before)
        Rig rm (21);
        rm.ed->clickPlay (true); rm.ed->refreshMeters();
        check (rm.proc->player.getMode() == M::Song && ! rm.ed->playSongBtn.getToggleState() && ! rm.ed->playBlockBtn.getToggleState(), "MUTATOR: SONG plays, the keys as before (unlit)");
        Rig rr (1);
        rr.ed->clickPlay (false); rr.ed->refreshMeters();
        check (rr.proc->player.getMode() == M::Block && ! rr.ed->playBlockBtn.getToggleState(), "a retro skin (DARK): BLOCK plays, the key as before (unlit)");
    }

    static bool macClean (juce::Component& page, juce::String& what)   // (nothing overlapping, nothing outside the page)
    {
        std::vector<juce::Component*> kids;
        for (auto* c : page.getChildren()) if (c->isVisible() && ! c->getBounds().isEmpty()) kids.push_back (c);
        int bad = 0;
        for (size_t i = 0; i < kids.size(); ++i)
        {
            const auto b = kids[i]->getBounds();
            if (! page.getLocalBounds().contains (b)) { ++bad; what << " out:" << b.toString(); }
            for (size_t j = i + 1; j < kids.size(); ++j)
                if (b.intersects (kids[j]->getBounds())) { ++bad; what << " [" << b.toString() << " x " << kids[j]->getBounds().toString() << "]"; }
        }
        return bad == 0;
    }
    static constexpr int kMacSizes[4][2] = { { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 2560, 1440 } };

    // MF-001: the MORPH FILTER's LFO SHAPE selector (POLAR), its control, one undo step, the knob in other skins
    static void macMorphShape (const juce::File& out)
    {
        line ("MF-001. MORPH FILTER LFO SHAPE: the selector and its preview (POLAR), the slot's control, undo; other skins keep a knob");
        using V = PaulaProcessor::EditorState::View;
        for (auto& d : kMacSizes)
        {
            Rig r (22, d[0], d[1]);
            auto& ed = *r.ed; auto& mx = ed.mixer; auto& st = r.proc->editorState;
            const int slot = prv::instrumentSlot (0, 0);
            r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (slot), prv::FxType::Morph); });
            r.proc->updateMixerEffects();
            st.instrument = 0; ed.refreshAll();
            ed.instruments.openEqFx(); pump (5);
            mx.openEffect (slot); pump (5);
            auto* sel = mx.lfoShapeSelector();
            const juce::String sz = juce::String (d[0]) + " x " + juce::String (d[1]) + ": ";
            // (after LFO DEPTH in reading order: beside it, or - when the row is full - first on the next row)
            const auto dp = mx.param[6]->getBounds();
            const bool after = sel != nullptr && ((sel->getBounds().getY() == dp.getY() && dp.getRight() <= sel->getBounds().getX() + 2)
                                                  || (sel->getBounds().getY() > dp.getBottom() && sel->getBounds().getX() <= mx.param[0]->getBounds().getX() + 2));
            const bool shown = sel != nullptr && sel->isVisible() && ! sel->getBounds().isEmpty() && ! mx.param[prv::kMorphLfoShape]->isVisible()
                               && mx.fxKnobGrid.contains (sel->getBounds()) && mx.param[6]->isVisible() && after;
            juce::String what;
            const bool clean = macClean (mx, what);   // (before the message is built: argument order is unspecified, so the overlaps are printed)
            check (shown && clean, sz + "the selector shown in the knobs' module right after LFO DEPTH (no LFO SHAPE knob), nothing overlapping" + what
                   + (sel ? " " + sel->getBounds().toString() : juce::String()) + " (LFO DEPTH " + dp.toString() + ", first knob " + mx.param[0]->getBounds().toString()
                   + ", module " + mx.fxKnobGrid.toString() + ", after " + juce::String ((int) after)
                   + (sel ? ", visible " + juce::String ((int) sel->isVisible()) : juce::String()) + ", LFO SHAPE knob " + juce::String ((int) mx.param[prv::kMorphLfoShape]->isVisible())
                   + ", depth shown " + juce::String ((int) mx.param[6]->isVisible()) + ")");
            if (sel == nullptr) continue;
            check (sel->shape() == 0, sz + "a new MORPH: SINE (the LFO as before)");
            // a click on the third key (SAW UP): the slot's control, one undo step
            const int steps0 = r.proc->history.undoCount();
            sel->mouseDown (mouseAt (*sel, sel->keyArea (2).getCentre())); pump (5);
            const auto& sl = r.proc->song.mixer.slot (slot);
            check (prv::fxChoice (sl.p[prv::kMorphLfoShape], prv::kMorphLfoShapes) == 2 && sel->shape() == 2 && r.proc->history.undoCount() == steps0 + 1
                   && r.proc->song.mixer.morphShapeOn && r.proc->song.usesMorphShape(),
                   sz + "SAW UP clicked: the control reads SAW UP (" + juce::String (prv::fxParamText (prv::FxType::Morph, prv::kMorphLfoShape, sl.p)) + "), the song's LFO SHAPEs on, one undo step");
            sel->mouseDown (mouseAt (*sel, sel->keyArea (5).getCentre())); pump (5);
            check (prv::fxChoice (sl.p[prv::kMorphLfoShape], prv::kMorphLfoShapes) == 5, sz + "S&H clicked: RANDOM S&H");
            r.proc->history.undo(); ed.refreshAll(); pump (5);
            check (prv::fxChoice (sl.p[prv::kMorphLfoShape], prv::kMorphLfoShapes) == 2 && sel->shape() == 2, sz + "UNDO: back to SAW UP, the selector following");
            r.proc->history.undo(); ed.refreshAll(); pump (5);
            check (sl.p[prv::kMorphLfoShape] == 0.0f && sel->shape() == 0 && ! r.proc->song.mixer.morphShapeOn, sz + "UNDO again: SINE, the song's switch off as it was");
            // the preview: the engine's own waveforms (two cycles)
            bool same = true;
            for (int sh = 0; sh < prv::kModWaveShapes - 1; ++sh)
                for (double x : { 0.05, 0.2, 0.3, 0.45, 0.6, 0.8, 0.95 })
                {
                    const double ph = x * 2.0 - std::floor (x * 2.0);
                    same &= prv::ui::LfoShapeSelector::previewAt (sh, x, 2) == prv::modWaveShape (sh, ph, 0.5f);
                }
            check (same, sz + "the preview draws the engine's waveforms (modWaveShape)");
            if (d[0] == 1440) { snapTo (ed, out, "mf001_morph_saw_up.png"); }
            st.view = V::Pattern; ed.setView (V::Pattern);
        }
        // MUTATOR: the control as a knob, its name and value
        {
            Rig r (21);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            const int slot = prv::instrumentSlot (0, 0);
            r.proc->withLock ([&] { auto& sl = r.proc->song.mixer.slot (slot); prv::initFxSlot (sl, prv::FxType::Morph); sl.p[prv::kMorphLfoShape] = 0.8f; r.proc->song.mixer.morphShapeOn = true; });
            r.proc->updateMixerEffects();
            r.proc->editorState.instrument = 0; ed.refreshAll();
            ed.instruments.openEqFx(); pump (5);
            mx.openEffect (slot); pump (5);
            check (! mx.lfoShapeSelector()->isVisible() && mx.param[prv::kMorphLfoShape]->isVisible() && mx.param[prv::kMorphLfoShape]->getLabel() == "LFO SHAPE"
                   && mx.param[prv::kMorphLfoShape]->value == 0.8f && mx.param[prv::kMorphLfoShape]->format (0.8f) == "SQUARE", "MUTATOR: LFO SHAPE as a knob reading SQUARE (the selector is POLAR's)");
        }
    }

    // MF-002: the mixer's 1-8 | 9-16 | ALL 16 (POLAR)
    static void macAll16 (const juce::File& out)
    {
        line ("MF-002. MIXER ALL 16: three tabs, every track with the returns and the master at one width, routing unchanged, the strips working");
        using V = PaulaProcessor::EditorState::View;
        for (auto& d : kMacSizes)
        {
            Rig r (22, d[0], d[1]);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; prv::initFxSlot (r.proc->song.mixer.slot (prv::trackSlot (11, 0)), prv::FxType::Delay); });
            r.proc->updateMixerEffects();
            ed.setView (V::Mixer); pump (5);
            mx.showStrips(); pump (5);
            const juce::String sz = juce::String (d[0]) + " x " + juce::String (d[1]) + ": ";
            auto mixerState = [&]
            {
                juce::String t;
                const auto& m = r.proc->song.mixer;
                for (int i = 0; i < prv::kTotalSlots; ++i) t << (int) m.slot (i).type << "," << (int) m.slot (i).bypass << ";";
                for (int c = 0; c < prv::kMixTracks; ++c) t << m.ch[c].send[0] << "/" << m.ch[c].send[1] << "/" << (int) m.ch[c].sendPre[0] << (int) m.ch[c].sendPre[1] << ";";
                return t;
            };
            const auto before = mixerState();
            // (MF-002 R2) the faders as drawn - painted, then read back from each strip: where the cap is, where its meter's plate
            // and its scale's marks are, at what size
            auto faders = [&]
            {
                std::vector<prv::ui::FaderMeter*> v;
                for (int i = 0; i < mx.stripCount(); ++i)
                    if (auto* c = mx.stripAt (i); c != nullptr && c->isVisible())
                        for (auto* ch : c->getChildren()) if (auto* f = dynamic_cast<prv::ui::FaderMeter*> (ch)) v.push_back (f);
                return v;
            };
            auto paintAll = [&] { (void) ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f); };
            auto fullSize = [&] (const char* view)
            {
                // 1-8 / 9-16: drawn exactly as before wherever the cap cleared its meter (1280 x 800 and up); at 1024 x 700 the cap ran
                // 7 px into the meter there too - corrected the same way: every cap clear
                paintAll();
                int n = 0; bool full = true, clear = true;
                for (auto* f : faders()) { ++n; full &= f->lastFit == 1.0f; clear &= f->lastFit == 1.0f || (f->lastCapR <= f->lastMeterL - 0.5f && f->lastCapL >= f->lastScaleR); }
                check (n >= 11 && (d[0] >= 1280 ? full : clear), sz + view + ": every fader (" + juce::String (n) + ") "
                       + (d[0] >= 1280 ? "drawn at full size, exactly as before" : "clear of its meter and marks (at this size the cap overlapped here too)") + " (MF-002)");
            };
            fullSize ("1-8");
            check (mx.stripTabKey (0).isVisible() && mx.stripTabKey (1).isVisible() && mx.stripTabKey (2).isVisible() && ! mx.stripPageBtn.isVisible()
                   && mx.stripTabKey (1).getButtonText() == "9-16" && mx.stripTabKey (2).getButtonText() == "ALL 16",
                   sz + "the tabs 1-8 | 9-16 | ALL 16 in place of the TRACKS key");
            auto shownTracks = [&] { juce::String t; for (int i = 0; i < 16; ++i) if (mx.stripAt (i)->isVisible()) t << (i + 1) << " "; return t.trim(); };
            auto exclusive = [&] (int v) { return mx.stripTabKey (v).getToggleState() && mx.stripTabKey ((v + 1) % 3).getToggleState() == false && mx.stripTabKey ((v + 2) % 3).getToggleState() == false; };
            check (mx.stripView() == 0 && exclusive (0) && shownTracks() == "1 2 3 4 5 6 7 8", sz + "1-8: tracks 1-8, its tab lit alone");
            mx.stripTabKey (1).onClick(); pump (5);
            check (mx.stripView() == 1 && exclusive (1) && shownTracks() == "9 10 11 12 13 14 15 16", sz + "9-16: tracks 9-16");
            fullSize ("9-16");
            mx.stripTabKey (2).onClick(); pump (5);
            const bool all = mx.stripView() == 2 && exclusive (2) && shownTracks().length() > 0 && shownTracks() == "1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16";
            // one width for every strip (tracks, returns, master), all inside the page, in order, not overlapping
            int w0 = -1, minW = 1 << 30, x = -1; bool sameW = true, order = true;
            for (int i = 0; i < prv::ui::MixerPage::kFirstGroupStrip; ++i)   // (the groups' strips are on the GROUPS view: hidden here)
            {
                auto* c = mx.stripAt (i);
                if (! c->isVisible()) { sameW = false; continue; }
                const auto b = c->getBounds();
                if (w0 < 0) w0 = b.getWidth();
                sameW &= std::abs (b.getWidth() - w0) <= 1;
                minW = std::min (minW, b.getWidth());
                order &= b.getX() > x && mx.getLocalBounds().contains (b);
                x = b.getRight();
            }
            juce::String what;
            bool groupsHidden = true; for (int i = prv::ui::MixerPage::kFirstGroupStrip; i < mx.stripCount(); ++i) groupsHidden = groupsHidden && ! mx.stripAt (i)->isVisible();
            check (all && sameW && order && groupsHidden && macClean (mx, what), sz + "ALL 16: 16 tracks, 2 returns and the master side by side, one width (" + juce::String (w0)
                   + " px), inside the page, nothing overlapping" + what);
            line ("  ALL 16 at " + juce::String (d[0]) + " x " + juce::String (d[1]) + ": strip width " + juce::String (minW) + " px (UI unit " + juce::String (prv::ui::Theme::px, 2) + ")");
            {
                // (MF-002 R2) the owner's report: a dark band over the right of every cap in ALL 16 - the meter's plate painted over
                // a cap too wide for the strip. Every cap now clear of its meter's plate and of its scale's marks, all 19 faders
                // (16 tracks, SEND A, SEND B, MASTER) at one size
                paintAll();
                int n = 0, clear = 0; float f0 = -1.0f; bool same = true; juce::String bad;
                for (auto* f : faders())
                {
                    ++n; if (f0 < 0) f0 = f->lastFit;
                    same &= std::abs (f->lastFit - f0) < 0.001f;
                    const bool ok = f->lastCapR <= f->lastMeterL - 0.5f && f->lastCapL >= f->lastScaleR;
                    clear += ok ? 1 : 0;
                    if (! ok) bad << " [cap " << juce::String (f->lastCapL, 1) << ".." << juce::String (f->lastCapR, 1) << " scale " << juce::String (f->lastScaleR, 1) << " meter " << juce::String (f->lastMeterL, 1) << "]";
                }
                check (n == prv::ui::MixerPage::kFirstGroupStrip && n == 19 && clear == n && same && f0 > 0.35f && f0 < 1.0f,
                       sz + "ALL 16: all " + juce::String (n) + " faders at one size (" + juce::String (f0, 2) + " of 1-8's, the cap's proportions kept), every cap clear of its meter and its dB marks (MF-002)" + bad);
                if ((d[0] == 1440 || d[0] == 2560) && ! faders().empty()) snapTo (*faders()[0], out, "mf002_fader_cap_all16_" + juce::String (d[0]) + ".png");
            }
            // the strips work in ALL: track 12's M mutes track 12; its insert and send are its own
            mx.stripMuteKey (11)->triggerClick(); settle();
            check (r.proc->player.mute[11].load(), sz + "ALL 16: track 12's M mutes track 12");
            mx.stripMuteKey (11)->triggerClick(); settle();
            check (! r.proc->player.mute[11].load(), sz + "and again unmutes it");
            check (mixerState() == before, sz + "switching the views changed nothing in the mixer (routing, sends, inserts)");
            if (d[0] == 1440 || d[0] == 1024) { r.play (40); ed.refreshMeters(); pump (5); snapTo (ed, out, "mf002_all16_" + juce::String (d[0]) + ".png"); }
            // 8 tracks: no tabs (as before)
            r.proc->withLock ([&] { r.proc->song.numTracks = 8; });
            mx.refresh(); mx.showStrips(); pump (5);
            check (! mx.stripTabKey (0).isVisible() && ! mx.stripPageBtn.isVisible() && shownTracks() == "1 2 3 4 5 6 7 8", sz + "8 tracks: no tabs, tracks 1-8");
        }
        // MUTATOR: its TRACKS key and two views as before; ALL refused
        {
            Rig r (21);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; });
            ed.setView (V::Mixer); pump (5); mx.showStrips(); pump (5);
            mx.setStripView (2); pump (5);
            check (mx.stripPageBtn.isVisible() && ! mx.stripTabKey (2).isVisible() && mx.stripView() == 1, "MUTATOR: the TRACKS key as before, no tabs; ALL not offered (POLAR's)");
        }
    }

    // MF-004: live modulation on POLAR's rotaries
    static void macLiveMod (const juce::File& out)
    {
        line ("MF-004. LIVE MODULATION ON THE ROTARIES: the range from every source, the engine's actual value as the marker, the knob's own value kept");
        using V = PaulaProcessor::EditorState::View;
        Rig r (22);
        auto& ed = *r.ed; auto& mx = ed.mixer; auto& pl = r.proc->player;
        const int slot = prv::trackSlot (0, 0);
        r.proc->withLock ([&]
        {
            auto& m = r.proc->song.mixer;
            prv::initFxSlot (m.slot (slot), prv::FxType::Morph);
            prv::initModulator (m.mods.mod[0], prv::ModSource::Lfo); m.mods.mod[0].route[0] = { slot, 1, 0.4f, 0.5f, "TRACK 1 MORPH FILTER: MORPH" };
            prv::initModulator (m.mods.mod[1], prv::ModSource::Lfo); m.mods.mod[1].p[1] = 0.8f; m.mods.mod[1].route[0] = { slot, 1, -0.2f, 0.5f, "TRACK 1 MORPH FILTER: MORPH" };
        });
        r.proc->updateMixerEffects();
        ed.setView (V::Mixer); pump (5);
        mx.openEffect (slot); pump (5);
        auto& k = *mx.param[1];
        const float base = r.proc->song.mixer.slot (slot).p[1];
        auto run = [&] (int blocks) { r.proc->withLock ([&] { if (! pl.isPlaying()) pl.playSong (0); }); r.play (blocks); mx.tick(); pump (2); };
        run (30);
        const auto& me = pl.mixer();
        const float eff = me.uiFxEff[slot][1].load();
        check (std::abs (k.modLo - juce::jlimit (0.0f, 1.0f, base - 0.6f)) < 1e-4f && std::abs (k.modHi - juce::jlimit (0.0f, 1.0f, base + 0.6f)) < 1e-4f,
               "two LFOs (+0.4 and -0.2, bipolar): the range " + juce::String (k.modLo, 3) + " .. " + juce::String (k.modHi, 3) + " (every source together, clamped)");
        check (k.modNow == eff && eff >= k.modLo - 1e-4f && eff <= k.modHi + 1e-4f, "the marker is the engine's value for the effect this block (" + juce::String (eff, 4) + ")");
        // it moves with the engine, not on its own
        float seen[6]; bool moves = false, follows = true;
        for (int i = 0; i < 6; ++i) { run (7); seen[i] = k.modNow; follows &= k.modNow == me.uiFxEff[slot][1].load(); if (i && std::abs (seen[i] - seen[0]) > 0.002f) moves = true; }
        check (moves && follows, "the marker moves as the LFOs move the control, always where the engine has it");
        check (k.value == base && r.proc->song.mixer.slot (slot).p[1] == base, "the knob's own value (pointer, magenta arc, the song) unchanged: the animation never writes back");
        // bypass one source, then remove the other: the range and the marker follow
        r.proc->withLock ([&] { r.proc->song.mixer.mods.mod[0].x.bypass = true; });
        run (20);
        check (std::abs (k.modLo - (base - 0.2f)) < 1e-4f && std::abs (k.modHi - (base + 0.2f)) < 1e-4f, "one LFO bypassed: the range is the other's alone");
        r.proc->withLock ([&] { r.proc->song.mixer.mods.mod[1].route[0] = prv::ModRoute {}; });
        run (20);
        check (k.modLo < 0 && k.modNow < 0, "the other's route removed: no range, no marker (the knob as it was)" + (k.modLo < 0 && k.modNow < 0 ? juce::String() :
               " - range " + juce::String (k.modLo, 4) + " .. " + juce::String (k.modHi, 4) + ", marker " + juce::String (k.modNow, 4) + ", engine " + juce::String (me.uiFxEff[slot][1].load(), 4)
               + ", knob " + juce::String (base, 4) + [&] { juce::String t; for (int m = 0; m < prv::kMods; ++m) { const auto& md = r.proc->song.mixer.mods.mod[m];
                   for (const auto& rt : md.route) if (rt.valid() && rt.target == slot) t << " mod" << m << (md.on() ? "+" : "-") << (md.x.bypass ? "B" : "") << ":" << rt.param << "/" << rt.amount; } return t; }()));
        // automation alone: the marker where the lane has it, no range
        r.proc->withLock ([&] { pl.mixer().setAutomation (slot, 2, 0.8f); });
        run (12);
        check (std::abs (mx.param[2]->modNow - 0.8f) < 1e-4f && mx.param[2]->modLo == mx.param[2]->modHi, "FREQ automated to 0.8: the marker there (" + juce::String (mx.param[2]->modNow, 3) + "), no range");
        r.proc->withLock ([&] { pl.mixer().releaseAutomation (slot, 2); r.proc->song.mixer.mods.mod[0].x.bypass = false; });
        // the effect bypassed: still modulated, but nothing live to show
        run (10);
        const bool liveBefore = k.modNow >= 0;
        r.proc->withLock ([&] { r.proc->song.mixer.slot (slot).bypass = true; });
        r.proc->updateMixerEffects();
        run (40);
        check (liveBefore && k.modLo >= 0 && k.modNow < 0, "the effect bypassed: the range stays, the marker goes (it isn't playing)");
        r.proc->withLock ([&] { r.proc->song.mixer.slot (slot).bypass = false; });
        r.proc->updateMixerEffects();
        run (20);
        // the picture: the knob with and without its modulation
        const auto a = k.createComponentSnapshot (k.getLocalBounds(), true, 1.0f);
        const float lo = k.modLo, hi = k.modHi, nw = k.modNow;
        k.setMod (-1, -1, -1);
        const auto b = k.createComponentSnapshot (k.getLocalBounds(), true, 1.0f);
        k.setMod (lo, hi, nw);
        int diff = 0;
        for (int y = 0; y < a.getHeight(); ++y) for (int x = 0; x < a.getWidth(); ++x) diff += a.getPixelAt (x, y) != b.getPixelAt (x, y);
        check (diff > 40, "POLAR's rotary draws the range arc and the marker (" + juce::String (diff) + " pixels differ)");
        snapTo (ed, out, "mf004_live_modulation.png");
        line ("  audit (rotary destinations): built-in effects' controls - modulators, MACROs, automation: the range and the engine's value (this check);"
              " PARAMS' controls - not modulation or automation destinations (their value is the engine's); the mixer strips' VOLUME / SENDS - destinations,"
              " drawn as faders and bars, not rotaries (unchanged); a plug-in's parameters - its own editor (never overlaid), no host-drawn rotary");
        // MUTATOR: as before (the routes' sum)
        Rig rm (21);
        rm.proc->withLock ([&]
        {
            auto& m = rm.proc->song.mixer;
            prv::initFxSlot (m.slot (slot), prv::FxType::Morph);
            prv::initModulator (m.mods.mod[0], prv::ModSource::Lfo); m.mods.mod[0].route[0] = { slot, 1, 0.4f, 0.5f, "TRACK 1 MORPH FILTER: MORPH" };
        });
        rm.proc->updateMixerEffects();
        rm.ed->setView (V::Mixer); pump (5); rm.ed->mixer.openEffect (slot); pump (5);
        rm.proc->withLock ([&] { rm.proc->player.playSong (0); }); rm.play (20); rm.ed->mixer.tick();
        const auto& km = *rm.ed->mixer.param[1];
        const float est = juce::jlimit (0.0f, 1.0f, rm.proc->song.mixer.slot (slot).p[1] + 0.4f * rm.proc->player.mixer().mods.uiOut[0].load());
        check (std::abs (km.modNow - est) < 1e-5f, "MUTATOR: its marker as before (the knob's value plus the routes' outputs)");
    }

    // MF-005: the EQ page's high-resolution spectrum (POLAR)
    static void macSpectrum (const juce::File& out)
    {
        line ("MF-005. EQ SPECTRUM: FFT size by rate, levels, two nearby tones resolved, silence, noise, resize, output untouched; CPU and resolution measured");
        using V = PaulaProcessor::EditorState::View;
        auto tone = [] (std::vector<float>& v, double sr, std::initializer_list<std::pair<double, double>> parts, double noise = 0.0)
        {
            uint32_t rr = 5;
            for (size_t i = 0; i < v.size(); ++i)
            {
                double x = 0;
                for (auto& [hz, a] : parts) x += a * std::sin (2.0 * 3.141592653589793 * hz * (double) i / sr);
                if (noise > 0) { rr = rr * 1664525u + 1013904223u; x += noise * ((double) (rr >> 8) / 16777216.0 - 0.5); }
                v[i] = (float) x;
            }
        };
        Rig r (22);
        auto& ed = *r.ed; auto& mx = ed.mixer;
        r.proc->editorState.instrument = 0; ed.refreshAll();
        ed.instruments.openEqFx(); pump (5);
        mx.openInstrumentEq (0); pump (5);
        auto& eq = mx.eqGraphView();
        check (eq.isVisible() && eq.fineAnalyser(), "POLAR's EQ page uses the high-resolution analyser");
        check (prv::ui::SpectrumAnalyser::orderFor (44100) == 13 && prv::ui::SpectrumAnalyser::orderFor (48000) == 13 && prv::ui::SpectrumAnalyser::orderFor (96000) == 14
               && prv::ui::SpectrumAnalyser::orderFor (88200) == 14, "the FFT size by rate: 8192 at 44.1 / 48 kHz, 16384 at 88.2 / 96 kHz (~170 ms)");
        std::vector<float> sig (16384);
        auto colAt = [&] (double hz) { const auto& c = eq.spectrumColumns(); const int n = (int) c.size(); return c[(size_t) juce::jlimit (0, n - 1, (int) (n * std::log (hz / 20.0) / std::log (1000.0)))]; };
        auto feed = [&] (int times) { for (int k = 0; k < times; ++k) eq.feedSpectrum (sig.data(), (int) sig.size()); };
        // a 1 kHz sine at -6 dBFS: its column reads -6 dB (the tilt is 0 at 1 kHz)
        tone (sig, 48000, { { 1000.0, 0.5 } });
        feed (20);
        const float at1k = colAt (1000.0);
        check (std::abs (at1k - (-6.02f)) < 1.0f, "1 kHz at -6 dBFS reads " + juce::String (at1k, 2) + " dB (within 1 dB)");
        // two low tones 15 Hz apart (40 / 55 Hz): resolved - two peaks, each within half a bin of its tone, at least 3 dB down between
        // them - at 8192 and 16384; at 4096 (bin 11.7 Hz) not (the control). (Two tones within a bin can cancel in it; a dip at the
        // midpoint alone is no proof, so the peaks are found)
        auto resolve = [&] (int order, juce::String& said)
        {
            eq.forcedOrder = order; eq.analyser().reset();
            std::vector<float> silence (16384, 0.0f);
            for (int k = 0; k < 60; ++k) eq.feedSpectrum (silence.data(), (int) silence.size());   // (the columns fall back)
            tone (sig, 48000, { { 40.0, 0.25 }, { 55.0, 0.25 } });
            feed (30);
            const auto& c = eq.spectrumColumns();
            const int n = (int) c.size();
            auto colOf = [&] (double hz) { return juce::jlimit (0, n - 1, (int) (n * std::log (hz / 20.0) / std::log (1000.0))); };
            auto hzOf = [&] (int x) { return 20.0 * std::pow (1000.0, (x + 0.5) / n); };
            const int x0 = colOf (28.0), x1 = colOf (80.0);
            float top = -1e9f; for (int x = x0; x <= x1; ++x) top = std::max (top, c[(size_t) x]);
            std::vector<int> peaks;
            for (int x = x0 + 1; x < x1; ++x) if (c[(size_t) x] >= c[(size_t) x - 1] && c[(size_t) x] > c[(size_t) x + 1] && c[(size_t) x] > top - 12.0f) peaks.push_back (x);
            const double bin = 48000.0 / (1 << order);
            said = juce::String ((int) peaks.size()) + " peak(s)";
            for (int x : peaks) said << " " << juce::String (hzOf (x), 1);
            if (peaks.size() != 2) return false;
            float low = 1e9f; for (int x = peaks[0]; x <= peaks[1]; ++x) low = std::min (low, c[(size_t) x]);
            const float dip = std::min (c[(size_t) peaks[0]], c[(size_t) peaks[1]]) - low;
            said << " Hz, " << juce::String (dip, 1) << " dB between";
            return std::abs (hzOf (peaks[0]) - 40.0) <= bin * 0.5 && std::abs (hzOf (peaks[1]) - 55.0) <= bin * 0.5 && dip >= 3.0f;
        };
        juce::String s12, s13, s14;
        const bool r12 = resolve (12, s12), r13 = resolve (13, s13), r14 = resolve (14, s14);
        eq.forcedOrder = 0;
        check (r13 && r14 && ! r12, "40 Hz and 55 Hz (15 Hz apart): resolved at 8192 (" + s13 + ") and 16384 (" + s14 + "); not at 4096 (" + s12 + ")");
        // silence: every column at the floor or below; noise: finite everywhere
        {
            eq.analyser().reset();
            std::vector<float> z (16384, 0.0f);
            for (int k = 0; k < 120; ++k) eq.feedSpectrum (z.data(), (int) z.size());
            bool floor = true; for (float c : eq.spectrumColumns()) floor &= c <= -84.0f + 0.01f || c < -80.0f;
            tone (sig, 48000, {}, 0.5); feed (10);
            bool finite = true; for (float c : eq.spectrumColumns()) finite &= std::isfinite (c);
            check (floor && finite, "silence: at the floor; white noise: every column finite");
        }
        // resize: a column per pixel at the new width, analysed as before
        {
            const int w0 = (int) eq.spectrumColumns().size();
            ed.setSize (1024, 700); pump (5);
            tone (sig, 48000, { { 1000.0, 0.5 } }); feed (10);
            const int w1 = (int) eq.spectrumColumns().size();
            check (w1 != w0 && std::abs (colAt (1000.0) - (-6.02f)) < 1.0f, "resized: " + juce::String (w0) + " -> " + juce::String (w1) + " columns, 1 kHz still " + juce::String (colAt (1000.0), 2) + " dB");
            ed.setSize (1440, 940); pump (5);
        }
        snapTo (eq, out, "mf005_eq_spectrum_1440.png");
        // the sound: the same with the EQ page's analyser running as without it (display only)
        {
            auto renderOut = [&] (bool showEq)
            {
                Rig q (22);
                if (showEq) { q.proc->editorState.instrument = 0; q.ed->refreshAll(); q.ed->instruments.openEqFx(); pump (5); q.ed->mixer.openInstrumentEq (0); pump (5); }
                q.proc->withLock ([&] { q.proc->player.playSong (0); });
                std::vector<float> all;
                juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer mb;
                for (int i = 0; i < 120; ++i) { b.clear(); q.proc->processBlock (b, mb); if (showEq) q.ed->mixer.eqGraphView().tick(); all.insert (all.end(), b.getReadPointer (0), b.getReadPointer (0) + 480); }
                return all;
            };
            check (renderOut (true) == renderOut (false), "the output with the EQ page's analyser running is identical to without it");
        }
        // MUTATOR: the analyser as before
        {
            Rig m (21);
            m.proc->editorState.instrument = 0; m.ed->refreshAll(); m.ed->instruments.openEqFx(); pump (5); m.ed->mixer.openInstrumentEq (0); pump (5);
            check (! m.ed->mixer.eqGraphView().fineAnalyser(), "MUTATOR: the EQ's spectrum as before");
        }
        // measurements (environment-sensitive: reported, never judged): CPU per analysis and the resolution at 44.1 / 48 / 96 kHz
        line ("  PROFILE MF-005 (this machine; one analysis = window, FFT, averaging, 1200 columns; ~30 a second):");
        for (double sr : { 44100.0, 48000.0, 96000.0 })
            for (int order : { 12, 13, 14 })
            {
                prv::ui::SpectrumAnalyser an; an.setOrder (order);
                std::vector<float> x (16384), cols;
                tone (x, sr, { { 440.0, 0.3 } }, 0.2);
                for (int k = 0; k < 3; ++k) an.analyse (x.data(), (int) x.size(), sr, 1200, cols);
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                for (int k = 0; k < 40; ++k) an.analyse (x.data(), (int) x.size(), sr, 1200, cols);
                const double ms = (juce::Time::getMillisecondCounterHiRes() - t0) / 40.0;
                line ("    " + juce::String (sr / 1000.0, 1) + " kHz  N " + juce::String (1 << order) + "  bin " + juce::String (sr / (1 << order), 2) + " Hz  window "
                      + juce::String (juce::roundToInt (1000.0 * (1 << order) / sr)) + " ms  " + juce::String (ms, 3) + " ms per analysis (" + juce::String (ms * 30.0 / 10.0, 2) + " % of a core at 30 a second)"
                      + (order == prv::ui::SpectrumAnalyser::orderFor (sr) ? "  <- chosen" : ""));
            }
    }

    // MF-006: POLAR's PARAMS page
    static void macParams (const juce::File& out)
    {
        line ("MF-006. PARAMS IN POLAR: rotaries at the FX dial, ADSR graphs, modules; every control kept, working, inside its module; other skins as before");
        using V = PaulaProcessor::EditorState::View;
        for (auto& d : kMacSizes)
        {
            Rig r (22, d[0], d[1]);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pp = ed.params;
            st.instrument = 0; ed.refreshAll();
            ed.instruments.openParams(); ed.resized(); pump (5);
            const juce::String sz = juce::String (d[0]) + " x " + juce::String (d[1]) + ": ";
            check (st.view == V::Params && pp.polarLayout(), sz + "PARAMS laid out in POLAR's design");
            // (MF-006 R2) beside the side panels, the instruments in view (the owner's choice, 14 Dec 2026 22:41)
            check (ed.sequence.isVisible() && ed.instruments.isVisible() && pp.getRight() <= ed.getWidth() && pp.getX() >= ed.instruments.getRight(),
                   sz + "beside the SEQUENCE, BLOCK and INSTRUMENTS panels (the knobs at " + juce::String (juce::roundToInt (pp.polarZ * 100.0f)) + "% of the concept's size)");
            // every control shown, inside the page, rotaries at the FX dial (or less only if the page is short)
            int shown = 0, bad = 0; juce::String what;
            for (auto* c : pp.polarControls())
                if (c->isVisible()) { ++shown; if (c->getBounds().isEmpty() || ! pp.getLocalBounds().contains (c->getBounds())) { ++bad; what << " " << c->getBounds().toString(); } }
            check (bad == 0 && shown >= 40 && macClean (pp, what), sz + juce::String (shown) + " controls shown, each inside the page, nothing overlapping" + what);
            // (MF-006 R2, the owner's rejection of the first layout: "miniature knobs") the concept's knobs - name and value under the
            // dial - larger than the FX page's 12-unit dial, the text a readable size
            bool rot = true;
            for (auto* sl : { &pp.atk, &pp.cutoff, &pp.fRel, &pp.pan, &pp.utility.width, &pp.utility.vol }) rot &= sl->rotary && sl->knob && sl->nameBelow;
            const float fxDial = prv::ui::MixerPage::fxDialUnits * prv::ui::Theme::px;
            check (rot && pp.dialPx >= fxDial * 1.2f && pp.dialLargePx >= fxDial * 1.5f && pp.atk.nameTextH >= 17.0f,
                   sz + "the concept's knobs, " + juce::String (pp.dialPx / fxDial, 2) + "x and (CUT, RES, VOL) " + juce::String (pp.dialLargePx / fxDial, 2)
                   + "x the FX page's dial; names and values " + juce::String (pp.atk.nameTextH, 1) + " units");
            // the modules fill the page: no stretch of empty plate (the owner's second screenshot), nothing cramped
            auto filled = [&]
            {
                juce::Rectangle<float> box; float area = 0;
                for (int m = 0; m < 6; ++m) if (! pp.moduleArea (m).isEmpty()) { box = box.isEmpty() ? pp.moduleArea (m) : box.getUnion (pp.moduleArea (m)); area += pp.moduleArea (m).getWidth() * pp.moduleArea (m).getHeight(); }
                const float keysTop = (float) std::min (pp.playBtn.getY(), pp.onBtn.getY());
                const float room = (float) pp.getWidth() * (keysTop - box.getY());
                return room > 0 ? area / room : 0.0f;
            };
            // the modules hold their controls
            auto in = [&] (int m, std::initializer_list<juce::Component*> cs) { bool ok = ! pp.moduleArea (m).isEmpty(); for (auto* c : cs) ok &= pp.moduleArea (m).contains (c->getBounds().toFloat()); return ok; };
            check (in (0, { &pp.envOnBtn, &pp.atk, &pp.dec, &pp.sus, &pp.rel }) && in (1, { &pp.fOff, &pp.fMore, &pp.modelBtn, &pp.slopeBtn, &pp.cutoff, &pp.reso, &pp.envAmt, &pp.keyTrk, &pp.fDrive, &pp.fMix, &pp.fChar })
                   && in (2, { &pp.fAtk, &pp.fDec, &pp.fSus, &pp.fRel }) && in (3, { &pp.pitchBox, &pp.fineBox, &pp.tuneBtn, &pp.syncBtn, &pp.linesBox, &pp.fitBtn, &pp.keepBtn, &pp.semiBox, &pp.phraseBtn })
                   && in (4, { &pp.amigaBtn, &pp.pan, &pp.utility }),
                   sz + "VOL ENVELOPE, FILTER, FILTER ENVELOPE, PITCH AND TIME, VOLUME each hold their controls");
            const auto& Tk = prv::ui::modern::live();
            check (pp.envelopeGraph (false).getHeight() >= Tk.s (40) && pp.envelopeGraph (true).getHeight() >= Tk.s (40)
                   && pp.moduleArea (0).contains (pp.envelopeGraph (false)) && pp.moduleArea (2).contains (pp.envelopeGraph (true)),
                   sz + "both envelopes have their ADSR graph in their module, at least 40 units high");
            check (filled() >= 0.85f, sz + "the modules fill " + juce::String (juce::roundToInt (filled() * 100.0f)) + "% of the page between the title and the keys (panels shown)");
            {
                // PANELS off (the owner's second screenshot: the whole width): the same checks, and the knobs and graphs take the room
                const float besideDial = pp.dialPx;
                ed.showPanels = false; ed.resized(); pump (5);
                int out2 = 0; juce::String w2;
                for (auto* c : pp.polarControls())
                    if (c->isVisible() && (c->getBounds().isEmpty() || ! pp.getLocalBounds().contains (c->getBounds()))) { ++out2; w2 << " " << c->getBounds().toString(); }
                const bool wideOk = out2 == 0 && macClean (pp, w2) && pp.dialPx >= besideDial - 0.01f && filled() >= 0.85f;   // (more room: never smaller knobs)
                check (wideOk, sz + "PANELS off: knobs " + juce::String (pp.dialPx / fxDial, 2) + "x / " + juce::String (pp.dialLargePx / fxDial, 2) + "x the FX dial, the modules fill "
                       + juce::String (juce::roundToInt (filled() * 100.0f)) + "%, the filter display " + (pp.moduleArea (5).isEmpty() ? juce::String ("not shown") : "across the top") + "; nothing overlapping or outside" + w2);
                if (d[0] == 1440 || d[0] == 2560) snapTo (ed, out, "mf006_params_wide_" + juce::String (d[0]) + ".png");
                ed.showPanels = true; ed.resized(); pump (5);
            }
            // the controls do what they did: the same mappings, one undo step a drag, defaults on a double-click
            auto& in0 = r.proc->song.instruments[0];
            const int u0 = r.proc->history.undoCount();
            pp.atk.setValue (prv::ui::ParamsPage::timeToSlider (0.25f), true);
            pp.cutoff.setValue (prv::ui::ParamsPage::cutoffToSlider (1200.0f), true);
            check (std::abs (in0.volEnv.attack - 0.25f) < 1e-3f && std::abs (in0.cutoff - 1200.0f) < 1.0f && r.proc->history.undoCount() >= u0 + 1,
                   sz + "ATK to 250 ms, CUT to 1.2 kHz: the instrument follows (the same mappings), undoable");
            pp.atk.setValue (0.0f, true); const float lo = in0.volEnv.attack; pp.atk.setValue (1.0f, true); const float hi = in0.volEnv.attack;
            check (std::abs (lo - 0.001f) < 1e-5f && std::abs (hi - 10.0f) < 1e-3f, sz + "ATK's range 1 ms .. 10 s as before");
            pp.atk.mouseDoubleClick (mouseAt (pp.atk, pp.atk.getLocalBounds().getCentre().toFloat()));
            check (std::abs (in0.volEnv.attack - 0.005f) < 1e-4f, sz + "double-click: ATK's default (5 ms)");
            pp.fLp.triggerClick(); settle();
            check (in0.filter == prv::FilterType::LowPass && pp.cutoff.getAlpha() == 1.0f, sz + "LOW: the filter on, its knobs lit");
            if (d[0] == 1440 || d[0] == 1024) snapTo (ed, out, "mf006_params_filter_low_" + juce::String (d[0]) + ".png");
            pp.fOff.triggerClick(); settle();
            check (in0.filter == prv::FilterType::Off && pp.cutoff.getAlpha() < 0.5f, sz + "OFF: the filter off, its knobs dimmed");
            if (d[0] == 1440 || d[0] == 1024) snapTo (ed, out, "mf006_params_filter_off_" + juce::String (d[0]) + ".png");
            pp.amigaBtn.triggerClick(); settle();
            const bool amiga = in0.amigaPan;
            pp.amigaBtn.triggerClick(); settle();
            check (amiga != in0.amigaPan, sz + "AMIGA L/R toggles");
            pp.resetBtn.triggerClick(); settle();
            check (std::abs (in0.volEnv.attack - 0.005f) < 1e-4f && std::abs (in0.cutoff - prv::Instrument().cutoff) < 1e-3f, sz + "RESET ALL: back to the defaults");
            pp.phraseBtn.triggerClick(); settle();
            check (pp.phrasesShown(), sz + "PHRASES... shows the phrases");
            pp.showPhrases (false);
            check (pp.playBtn.isVisible() && pp.learnA.isVisible() && pp.learnB.isVisible() && pp.pluginBtn.isVisible() && pp.tuneBtn.isVisible() && pp.keepBtn.isVisible()
                   && pp.onBtn.isVisible() && pp.trackBox.isVisible(), sz + "HOLD TO PLAY, LEARN A / B, PLUG-IN / MIDI OUT, TUNE TO C, KEEP PITCH, ON and TRACK all there");
        }
        // other skins: the page as before (sliders, no modules)
        for (int skin : { 21, 1 })
        {
            Rig r (skin);
            r.proc->editorState.instrument = 0; r.ed->refreshAll();
            r.ed->instruments.openParams(); r.ed->resized(); pump (5);
            auto& pp = r.ed->params;
            check (! pp.polarLayout() && ! pp.atk.rotary && ! pp.cutoff.rotary && ! pp.utility.knobs, juce::String (skin == 21 ? "MUTATOR" : "DARK") + ": PARAMS as before (sliders)");
        }
    }

    // (owner's requests, 14 Dec 2026 21:09 / 22:46) the sequencer's 16 tracks in POLAR: 16 CH beside the side panels, FULL at the
    // window's width (as the mixer's ALL 16)
    static void macSeqAll16 (const juce::File& out)
    {
        line ("SEQUENCER 16 TRACKS (POLAR): 1-8 | 9-16 | 16 CH (beside the side panels) | FULL (the window's width); note and instrument at a readable size; the cursor on them; 1-8 / 9-16 and other skins as before");
        using PE = prv::ui::PatternEditor;
        for (auto& d : kMacSizes)
        {
            Rig r (22, d[0], d[1]);
            auto& ed = *r.ed; auto& pat = ed.pattern; auto& bar = ed.bankBar; auto& st = r.proc->editorState;
            const auto& Tk = prv::ui::modern::live();
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; });
            ed.refreshAll(); ed.resized(); pump (5);
            const juce::String sz = juce::String (d[0]) + " x " + juce::String (d[1]) + ": ";
            const float px8 = pat.fontPx();
            check (bar.isVisible() && bar.banks() == 4 && ! pat.allTracksShown() && pat.visibleTracks() == 8 && ed.sequence.isVisible(),
                   sz + "four keys (1-8, 9-16, 16 CH, FULL); 1-8 as before: 8 tracks beside the side panels");
            // each mode: all 16 tracks, inside the pattern; the note and instrument end before the track's meter
            auto layoutOk = [&] (const char* mode, float meterUnits)
            {
                const float fp = pat.fontPx(), cw = fp * prv::ui::PixelFont::kCellW;
                const bool inside = pat.trackLeft (15) + pat.trackW() <= (float) pat.getWidth() - pat.arrowsW() + 1.0f;
                const bool alone = pat.noteOnly();
                const float textEnd = pat.gutter() + (alone ? 3.0f : 6.0f) * cw, meterAt = pat.trackW() - Tk.s (meterUnits);
                check (pat.allTracksShown() && pat.visibleTracks() == 16 && pat.firstTrack() == 0 && inside && textEnd <= meterAt + 0.5f && fp >= 0.8f,
                       sz + mode + ": all 16 tracks inside the pattern; " + (alone ? "the note alone (no room for the instrument beside the panels) " : "the note and instrument ")
                       + juce::String (7.0f * fp, 1) + " px high ("
                       + juce::String (fp / px8, 2) + "x the 8-track view's), ending before the meter (" + juce::String (textEnd, 1) + " of " + juce::String (meterAt, 1) + " px)");
            };
            // 16 CH: beside the side panels - the instruments still there to pick from
            bar.mouseDown (mouseAt (bar, bar.bankRect (2).getCentre())); pump (5);
            check (pat.tightTracks() && ed.sequence.isVisible() && ed.instruments.isVisible() && ed.blockPanel.isVisible(),
                   sz + "16 CH: the SEQUENCE, BLOCK and INSTRUMENTS panels stay in view");
            layoutOk ("16 CH", 3.0f);
            snapTo (ed, out, "seq_16ch_" + juce::String (d[0]) + ".png");
            // FULL: the window's width
            bar.mouseDown (mouseAt (bar, bar.bankRect (3).getCentre())); pump (5);
            check (pat.fullTracksShown() && ! ed.sequence.isVisible() && ! ed.instruments.isVisible() && pat.getWidth() > ed.getWidth() * 3 / 4,
                   sz + "FULL: the side panels folded away while it shows (the window's width, as the mixer's ALL 16)");
            layoutOk ("FULL", 6.0f);
            st.track = 0; st.column = 0;
            pat.moveColumn (1); pat.moveColumn (1);
            const bool onIns = st.track == 0 && st.column == 2;
            pat.moveColumn (1);
            check (onIns && st.track == 1 && st.column == 0, sz + "the cursor: note, instrument, instrument, then the next track's note (the effect columns folded)");
            snapTo (ed, out, "seq_full_" + juce::String (d[0]) + ".png");
            bar.mouseDown (mouseAt (bar, bar.bankRect (1).getCentre())); pump (5);
            check (! pat.allTracksShown() && pat.visibleTracks() == 8 && pat.firstTrack() == 8 && ed.sequence.isVisible() && pat.numColumns() == 6,
                   sz + "9-16: tracks 9-16 with all their columns, the side panels back");
            bar.mouseDown (mouseAt (bar, bar.bankRect (0).getCentre())); pump (5);
            check (pat.firstTrack() == 0 && pat.visibleTracks() == 8, sz + "1-8 again");
        }
        for (int skin : { 21, 1 })
        {
            Rig r (skin);
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; });
            r.ed->refreshAll(); r.ed->resized(); pump (5);
            check (r.ed->bankBar.banks() == 2 && ! r.ed->pattern.allTracksShown(), juce::String (skin == 21 ? "MUTATOR" : "DARK") + ": 1-8 / 9-16 as before (no 16 CH / FULL)");
        }
    }


    // ---------------------------------------------------------------- MF-007: every spectrum returns to its floor
    // Deterministic: the player renders 1/30 s a frame (3, 3, 4 blocks of 480 at 48 kHz) and each display's frame is given its time
    // (tickAt), so the frame count is exact; the decay is measured from the moment the output falls silent (-96 dBFS) to the
    // display's floor - the columns, then the peak hold - and checked against the shared ballistics' own bound
    static void mf007Spectra (const juce::File&)
    {
        line ("MF-007. SPECTRA: columns and peak hold return to the floor after the sound ends, on every display; tails shown, not cut on note-off; no stale or leaked frames; decay measured");
        using V = PaulaProcessor::EditorState::View;
        using prv::ui::SpectrumBallistics; using prv::ui::SpectrumSource;
        const float kFrame = 1.0f / 30.0f;
        auto secs = [&] (int frames) { return juce::String (frames * kFrame, 2) + " s"; };
        // ---- 1. the shared ballistics alone
        {
            const float floorDb = -84.0f, top = -10.0f;
            SpectrumBallistics b; b.resize (8, floorDb);
            std::vector<float> loud (8, top), quiet (8, -400.0f);
            b.step (loud.data(), floorDb);
            int colAt = -1, peakAt = -1; bool held = true;
            for (int f = 1; f <= 600 && peakAt < 0; ++f)
            {
                b.step (quiet.data(), floorDb);
                if (f <= SpectrumBallistics::kHold && b.highestPeak() < top) held = false;
                if (colAt < 0 && b.highest() <= floorDb) colAt = f;
                if (b.atFloor (floorDb)) peakAt = f;
            }
            const int colBound = (int) std::ceil ((top - floorDb) / SpectrumBallistics::kFall);
            const int peakBound = SpectrumBallistics::kHold + 1 + (int) std::ceil ((top - floorDb) / SpectrumBallistics::kPeakFall);
            check (colAt > 0 && colAt <= colBound, "shared ballistics: the columns fall 74 dB to the floor in " + juce::String (colAt) + " frames (" + secs (colAt) + "; bound " + juce::String (colBound) + ")");
            check (held, "the peak hold stays put for 45 frames (1.5 s) after the last rise");
            check (peakAt > 0 && peakAt <= peakBound, "then the peak hold falls to the floor: " + juce::String (peakAt) + " frames (" + secs (peakAt) + "; bound " + juce::String (peakBound) + ")");
            SpectrumBallistics c; c.resize (8, floorDb);
            for (int f = 0; f < 600; ++f) c.step (loud.data(), floorDb);
            check (! c.atFloor (floorDb) && c.highest() == top, "control: a display held on its last frame (the reported fault) stays at " + juce::String (c.highest(), 1) + " dB - the floor checks can fail");
        }
        // ---- 2. the shared source on a real tap
        {
            auto tap = std::make_unique<prv::AudioTap>();
            SpectrumSource src;
            std::vector<float> L (480, 0.5f), R (480, 0.5f), Z (16384, 0.0f);
            tap->push (L.data(), R.data(), 480);
            src.restart (tap->count());
            const bool emptyAtStart = src.allSilent();
            tap->push (L.data(), R.data(), 480);
            const bool first = src.fromTap (*tap);
            tap->push (L.data(), R.data(), 480);
            const bool second = src.fromTap (*tap), none = src.fromTap (*tap);
            check (emptyAtStart && ! first && second && ! none && ! src.allSilent() && src.data()[src.size() - 1] != 0.0f,
                   "source: starts empty; the block on its way when the source changed is skipped; new samples taken; nothing new -> nothing taken");
            int f = 0; while (! src.allSilent() && f < 100) { src.silenceFor (kFrame, 48000.0); ++f; }
            check (src.allSilent() && f == (int) std::ceil (16384.0 / 1600.0), "nothing coming: the history moves on into silence at the real rate (" + juce::String (f) + " frames for its 16384 samples)");
            tap->push (L.data(), R.data(), 480); src.fromTap (*tap);
            tap->clear();
            const bool cleared = ! src.fromTap (*tap) && src.allSilent();
            check (cleared, "a cleared tap (a song loaded): the source starts again, empty - nothing of the old song kept");
            src.push (L.data(), 480); src.push (Z.data(), 16384);
            check (src.allSilent(), "silence that arrives as samples (the output while nothing plays) counts as silence");
            src.push (L.data(), 100); src.push (Z.data(), 200);
            check (! src.allSilent(), "control: a little sound in the history is not silence");
        }
        // ---- 3. every display, the real player behind it
        Rig r (22);
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pl = r.proc->player; auto& mx = ed.mixer;
        const float kInsFloor = prv::ui::Spectrum::kLowDb, kEqFloor = prv::ui::EqGraph::kSpectrumFloorDb;
        r.proc->withLock ([&]
        {
            auto& s = r.proc->song;
            auto& hit = s.instruments[2]; hit.clear(); hit.name = "HIT"; hit.volume = 64; hit.data.assign (4800, 0);   // a short drum: 0.1 s
            uint32_t rr = 3;
            for (size_t i = 0; i < hit.data.size(); ++i) { rr = rr * 1664525u + 1013904223u; hit.data[i] = (int16_t) (std::exp (-(double) i / 700.0) * (double) ((int) (rr >> 17) - 16384)); }
            auto& sus = s.instruments[4]; sus.clear(); sus.name = "SUSTAIN"; sus.volume = 64; sus.data.assign (4800, 0);   // a sustained bass: a looped 55 Hz-ish tone
            for (size_t i = 0; i < sus.data.size(); ++i) sus.data[i] = (int16_t) (14000.0 * std::sin (2.0 * 3.141592653589793 * 10.0 * (double) i / 4800.0) + 3000.0 * std::sin (2.0 * 3.141592653589793 * 60.0 * (double) i / 4800.0));
            sus.loopStart = 0; sus.loopLength = 4800;
            sus.volEnv = prv::Envelope { true, 0.005f, 0.1f, 1.0f, 0.2f };
            s.instruments[5] = sus; s.instruments[5].name = "LONG RELEASE"; s.instruments[5].volEnv.release = 3.0f;   // a long release
            s.instruments[6] = hit; s.instruments[6].name = "HIT REVERB";
            prv::initFxSlot (s.mixer.slot (prv::instrumentSlot (6, 0)), prv::FxType::Reverb);                       // a reverb tail
            s.instruments[7] = hit; s.instruments[7].name = "HIT DELAY";
            prv::initFxSlot (s.mixer.slot (prv::instrumentSlot (7, 0)), prv::FxType::Delay);                        // a delay tail
        });
        r.proc->updateMixerEffects();
        juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
        int k = 0; double ms = 0;
        auto frame = [&] (const std::function<void (double)>& tick)
        {
            float pk = 0;
            for (int i = 0, nb = (k++ % 3 == 2 ? 4 : 3); i < nb; ++i)
            {
                buf.clear(); r.proc->processBlock (buf, midi);
                pk = std::max ({ pk, buf.getMagnitude (0, 0, 480), buf.getMagnitude (1, 0, 480) });
            }
            ms += 1000.0 / 30.0;
            tick (ms);
            return pk;
        };
        struct Display { juce::String name; std::function<void (double)> tick; std::function<const SpectrumBallistics& ()> ball; float floorDb; std::function<void (int)> select; };
        auto settle = [&] (Display& d) { ms = juce::Time::getMillisecondCounterHiRes() + 2000.0; d.tick (ms); for (int i = 0; i < 40; ++i) frame (d.tick); };
        // a sound: started, held, ended; then frames until the display is at its floor
        struct Result { float up = -1000, atSilence = -1000, peakAtSilence = -1000; int silentAt = -1, colsAt = -1, peaksAt = -1, tailFrames = 0; bool tailShown = true; bool loopHeld = true; };
        auto run = [&] (Display& d, std::function<void()> start, int holdFrames, std::function<void()> end, bool loopCheck)
        {
            Result res;
            settle (d);
            r.proc->withLock (start);
            for (int f = 0; f < holdFrames; ++f)
            {
                frame (d.tick);
                res.up = std::max (res.up, d.ball().highest());
                if (loopCheck && f > 8 && d.ball().highest() < d.floorDb + 20.0f) res.loopHeld = false;
            }
            if (end) r.proc->withLock (end);
            int quietRun = 0;
            for (int f = 0; f < 1500; ++f)
            {
                const float pk = frame (d.tick);
                const auto& b = d.ball();
                res.up = std::max (res.up, b.highest());
                if (pk > 1.6e-5f) { quietRun = 0; res.silentAt = -1; ++res.tailFrames; if (pk > 1.0e-3f && b.highest() < d.floorDb + 6.0f) res.tailShown = false; continue; }
                if (res.silentAt < 0) { res.silentAt = f; res.atSilence = b.highest(); res.peakAtSilence = b.highestPeak(); }
                ++quietRun;
                if (res.colsAt < 0 && b.highest() <= d.floorDb + 0.01f) res.colsAt = f - res.silentAt;
                if (res.peaksAt < 0 && b.atFloor (d.floorDb)) { res.peaksAt = f - res.silentAt; break; }
            }
            return res;
        };
        // the bound from the shared ballistics: the tap's quarter second (8 frames), the analyser's window leaving (6), then the fall
        auto bounds = [&] (const Result& q, float floorDb, int& colB, int& peakB)
        {
            colB = 8 + 6 + 2 + (int) std::ceil (std::max (0.0f, q.atSilence - floorDb) / SpectrumBallistics::kFall);
            peakB = 8 + 6 + 2 + SpectrumBallistics::kHold + 1 + (int) std::ceil (std::max (0.0f, q.peakAtSilence - floorDb) / SpectrumBallistics::kPeakFall);
        };
        juce::StringArray measured;
        auto judge = [&] (Display& d, const juce::String& what, const Result& q, bool needTail, bool loopCheck)
        {
            int colB = 0, peakB = 0; bounds (q, d.floorDb, colB, peakB);
            check (q.up > d.floorDb + 20.0f, d.name + ", " + what + ": the sound is shown (up to " + juce::String (q.up - d.floorDb, 1) + " dB over the floor)");
            if (loopCheck) check (q.loopHeld, d.name + ", " + what + ": shown all the while it loops (never falls while it sounds)");
            if (needTail) check (q.tailShown && q.tailFrames > 10, d.name + ", " + what + ": the tail is shown while heard (" + secs (q.tailFrames) + " of it) - not cleared on the note-off or STOP");
            check (q.silentAt >= 0 && q.colsAt >= 0 && q.colsAt <= colB, d.name + ", " + what + ": the columns at the floor " + secs (q.colsAt) + " after the output fell silent (bound " + secs (colB) + ")");
            check (q.peaksAt >= 0 && q.peaksAt <= peakB, d.name + ", " + what + ": the peak hold at the floor " + secs (q.peaksAt) + " after (bound " + secs (peakB) + ")");
            measured.add (d.name + " | " + what + " | " + juce::String (q.atSilence, 1) + " | " + juce::String (q.peakAtSilence, 1) + " | " + secs (q.colsAt) + " | " + secs (q.peaksAt) + " | " + secs (q.tailFrames));
        };
        // the displays
        st.instrument = 0; st.view = V::Params; ed.refreshAll(); ed.resized(); pump (5);
        auto& strip = ed.spectrum;
        auto& band = ed.params.filterScope.spectrum();
        auto& inst = mx.instrumentSpectrum();
        std::vector<Display> ins {
            { "PARAMS strip", [&] (double t) { strip.tickAt (t); }, [&]() -> const SpectrumBallistics& { return strip.ballistics(); }, kInsFloor, [&] (int i) { strip.setInstrument (i); } },
            { "FILTER SPECTRUM band", [&] (double t) { band.tickAt (t); }, [&]() -> const SpectrumBallistics& { return band.ballistics(); }, kInsFloor, [&] (int i) { band.setInstrument (i); } },
            { "instrument effect spectrum", [&] (double t) { inst.tickAt (t); }, [&]() -> const SpectrumBallistics& { return inst.ballistics(); }, kInsFloor, [&] (int i) { inst.setInstrument (i); } } };
        strip.setInstrument (0);
        check (strip.traceStyle(), "PARAMS strip (POLAR, an instrument's own): the continuous trace (no bars)");
        auto jam = [&] (int i) { return [&pl, i] { pl.jamNoteOn (48, i, 120); }; };
        auto off = [&pl] { pl.jamNoteOff (48); };
        auto stopAll = [&pl] { pl.jamNoteOff (48); pl.stop(); };
        auto scenarios = [&] (Display& d)
        {
            d.select (2); judge (d, "short drum", run (d, jam (2), 2, nullptr, false), false, false);
            d.select (4); judge (d, "sustained bass", run (d, jam (4), 60, off, true), false, true);
            d.select (5); judge (d, "long release (3 s)", run (d, jam (5), 30, off, false), true, false);
            d.select (0); judge (d, "looping sample", run (d, jam (0), 90, off, true), false, true);
            d.select (6); judge (d, "reverb tail after STOP", run (d, jam (6), 4, stopAll, false), true, false);
            d.select (7); judge (d, "delay tail", run (d, jam (7), 4, off, false), true, false);
        };
        for (auto& d : ins) { scenarios (d); d.select (-1); }
        // the EQ page: an instrument's EQ and a track's
        st.view = V::Mixer; ed.instruments.openEqFx(); pump (5); mx.openInstrumentEq (0); pump (5);
        auto& eq = mx.eqGraphView();
        check (eq.isVisible() && eq.fineAnalyser(), "the instrument EQ page is shown (POLAR's analyser)");
        Display eqIns { "instrument EQ", [&] (double t) { eq.tickAt (t); }, [&]() -> const SpectrumBallistics& { return eq.ballistics(); }, kEqFloor, [&] (int i) { eq.setInstrument (i); } };
        scenarios (eqIns);
        // ---- switching: nothing of one instrument shown on another's display (the tap is the chosen one's; a switch starts again)
        {
            auto& d = ins[0];
            d.select (0); settle (d);
            r.proc->withLock (jam (4));
            float leak = -1000; for (int f = 0; f < 30; ++f) { frame (d.tick); leak = std::max (leak, d.ball().highest()); }
            check (leak <= d.floorDb + 0.01f, "instrument switching: instrument 05 playing, instrument 01's display stays at its floor (" + juce::String (leak, 1) + " dB)");
            d.select (4); for (int f = 0; f < 20; ++f) frame (d.tick);
            const float shown = d.ball().highest();
            d.select (0);
            const bool atOnce = d.ball().atFloor (d.floorDb);
            float after = -1000; for (int f = 0; f < 30; ++f) { frame (d.tick); after = std::max (after, d.ball().highest()); }
            check (shown > d.floorDb + 20.0f && atOnce && after <= d.floorDb + 0.01f, "switched to 05 it shows (" + juce::String (shown - d.floorDb, 1) + " dB over), back to 01 while 05 still sounds: at the floor at once and after (no stale peaks)");
            // another display taking the shared tap: this one starts again and shows nothing of the other instrument
            d.select (0); for (int f = 0; f < 4; ++f) frame (d.tick);
            eq.setInstrument (4); for (int f = 0; f < 10; ++f) frame (eqIns.tick);
            float stolen = -1000; for (int f = 0; f < 10; ++f) { frame (d.tick); stolen = std::max (stolen, d.ball().highest()); }
            check (stolen <= d.floorDb + 0.01f, "the instrument tap taken by another display (EQ of 05): instrument 01's display shows none of 05 (" + juce::String (stolen, 1) + " dB)");
            r.proc->withLock (stopAll); for (int f = 0; f < 60; ++f) frame (d.tick);
            d.select (-1);
        }
        // ---- a song load while an instrument's display shows it (the tap cleared, the count back): cleared at the next frame
        {
            auto& d = ins[0];
            d.select (4); settle (d);
            r.proc->withLock (jam (4)); for (int f = 0; f < 20; ++f) frame (d.tick);
            const float before = d.ball().highest();
            auto again = song();
            r.proc->replaceSong (std::move (*again));
            frame (d.tick);
            check (before > d.floorDb + 20.0f && d.ball().atFloor (d.floorDb), "song loaded while the PARAMS strip showed instrument 05: its spectrum and peak hold cleared at the next frame");
            d.select (-1);
            // (from here the test song's own instruments: 01 AMEN BREAK, 02 REESE BASS)
        }
        // ---- a track's EQ: track switching; the song and STOP (its tails)
        {
            Display eqTrk { "track EQ", [&] (double t) { eq.tickAt (t); }, [&]() -> const SpectrumBallistics& { return eq.ballistics(); }, kEqFloor, [&] (int t) { eq.setTrack (t); } };
            eqTrk.select (0);
            judge (eqTrk, "song, then STOP", run (eqTrk, [&pl] { pl.playSong (0); }, 90, stopAll, true), false, true);
            eqTrk.select (5); settle (eqTrk);
            r.proc->withLock ([&pl] { pl.playSong (0); });
            float silentTrack = -1000; for (int f = 0; f < 30; ++f) { frame (eqTrk.tick); silentTrack = std::max (silentTrack, eqTrk.ball().highest()); }
            eqTrk.select (0); for (int f = 0; f < 30; ++f) frame (eqTrk.tick);
            const float shown = eqTrk.ball().highest();
            eqTrk.select (5);
            const bool atOnce = eqTrk.ball().atFloor (eqTrk.floorDb);
            float after = -1000; for (int f = 0; f < 30; ++f) { frame (eqTrk.tick); after = std::max (after, eqTrk.ball().highest()); }
            check (silentTrack <= kEqFloor + 0.01f && shown > kEqFloor + 20.0f && atOnce && after <= kEqFloor + 0.01f,
                   "track switching while the song plays: track 6 (empty) at its floor, track 1 shown (" + juce::String (shown - kEqFloor, 1) + " dB over), back to 6: at the floor at once and after");
            // a song load while it shows the song: the next frame starts again (nothing of the old song)
            eqTrk.select (0); for (int f = 0; f < 30; ++f) frame (eqTrk.tick);
            const float before = eqTrk.ball().highest();
            r.proc->replaceSong (std::move (*song()));
            frame (eqTrk.tick);
            check (before > kEqFloor + 20.0f && eqTrk.ball().atFloor (kEqFloor), "song loaded while the track EQ showed the song: its spectrum and peak hold cleared at the next frame");
        }
        // ---- the main strip (the output)
        {
            Display main { "main strip", [&] (double t) { strip.tickAt (t); }, [&]() -> const SpectrumBallistics& { return strip.ballistics(); }, kInsFloor, [&] (int) { strip.setInstrument (-1); } };
            main.select (-1);
            st.view = V::Pattern; ed.refreshAll(); pump (3);
            judge (main, "song, then STOP", run (main, [&pl] { pl.playSong (0); }, 90, stopAll, true), false, true);
            // a song load: the main strip starts again empty (nothing of the old frames), then shows only what the output still plays
            settle (main); r.proc->withLock ([&pl] { pl.playSong (0); }); for (int f = 0; f < 30; ++f) frame (main.tick);
            const float before = main.ball().highest();
            r.proc->replaceSong (std::move (*song()));
            frame (main.tick);
            const bool atOnce = main.ball().atFloor (kInsFloor);
            // then only what the output itself still plays (the stopped song's own fade - genuine sound, shown), to its floor after it
            int silentAt = -1, floorAt = -1; float topAt = -1000, peakAt = -1000;
            for (int f = 0; f < 400 && floorAt < 0; ++f)
            {
                const float pk = frame (main.tick);
                if (pk > 1.6e-5f) { silentAt = -1; continue; }
                if (silentAt < 0) { silentAt = f; topAt = main.ball().highest(); peakAt = main.ball().highestPeak(); }
                if (main.ball().atFloor (kInsFloor)) floorAt = f - silentAt;
            }
            Result q; q.atSilence = topAt; q.peakAtSilence = peakAt; int colB = 0, peakB = 0; bounds (q, kInsFloor, colB, peakB);
            check (before > kInsFloor + 20.0f && atOnce && ! pl.isPlaying() && silentAt >= 0 && floorAt >= 0 && floorAt <= peakB,
                   "main strip: a song loaded while it played - cleared at the next frame; then only the output's own fade, silent " + secs (silentAt)
                   + " after the load; at the floor " + secs (floorAt) + " after that (bound " + secs (peakB) + ")");
        }
        // ---- extended silence: at the floor it stays there and analyses nothing (no CPU spent on silence)
        {
            Display d = ins[0]; d.select (0);
            settle (d);
            for (int f = 0; f < 30; ++f) frame (d.tick);
            const auto runs0 = strip.fine.analyses();
            bool stayed = true; for (int f = 0; f < 900; ++f) { frame (d.tick); stayed = stayed && d.ball().atFloor (d.floorDb); }
            const auto ran = strip.fine.analyses() - runs0;
            check (stayed && ran == 0, "30 s of silence: the display stays at its floor and runs no analysis (" + juce::String ((int) ran) + " analyses)");
            eq.setInstrument (0); settle (eqIns);
            const auto e0 = eq.analyser().analyses();
            bool eqStayed = true; for (int f = 0; f < 300; ++f) { frame (eqIns.tick); eqStayed = eqStayed && eq.ballistics().atFloor (kEqFloor); }
            check (eqStayed && eq.analyser().analyses() == e0, "the EQ page in 10 s of silence: at its floor, no analysis (" + juce::String ((int) (eq.analyser().analyses() - e0)) + ")");
            d.select (-1);
        }
        // ---- CPU (this machine; environment-sensitive: measurements, not checks)
        {
            Display d = ins[0]; d.select (0); settle (d);
            r.proc->withLock (jam (0));
            double soundMs = 0; int n = 0;
            for (int f = 0; f < 60; ++f) { frame ([&] (double t) { const double t0 = juce::Time::getMillisecondCounterHiRes(); d.tick (t); soundMs += juce::Time::getMillisecondCounterHiRes() - t0; ++n; }); }
            r.proc->withLock (stopAll);
            for (int f = 0; f < 400; ++f) frame (d.tick);
            double silentMs = 0; int m = 0;
            for (int f = 0; f < 60; ++f) { frame ([&] (double t) { const double t0 = juce::Time::getMillisecondCounterHiRes(); d.tick (t); silentMs += juce::Time::getMillisecondCounterHiRes() - t0; ++m; }); }
            line ("        (measured, this machine: a PARAMS strip frame " + juce::String (soundMs / n, 3) + " ms with sound (analysis " + juce::String (strip.fine.lastAnalysisMs(), 3) + " ms), "
                  + juce::String (silentMs / m, 4) + " ms silent at the floor)");
            d.select (-1);
        }
        line ("        decay measured (display | sound | columns at silence dB | peak hold at silence dB | columns to floor | peak hold to floor | tail shown):");
        for (auto& m : measured) line ("          " + m);
        // ---- other skins: the same ballistics and source (MUTATOR: the bars)
        {
            Rig q (21);
            auto& sp = q.ed->spectrum;
            sp.setInstrument (-1);
            juce::AudioBuffer<float> b2 (2, 480);
            double t = juce::Time::getMillisecondCounterHiRes() + 2000.0; sp.tickAt (t);
            q.proc->withLock ([&] { q.proc->player.playSong (0); });
            float up = -1000;
            for (int f = 0; f < 60; ++f) { for (int i = 0; i < 3; ++i) { b2.clear(); q.proc->processBlock (b2, midi); } t += 1000.0 / 30.0; sp.tickAt (t); up = std::max (up, sp.ballistics().highest()); }
            q.proc->withLock ([&] { q.proc->player.stop(); });
            int f = 0;
            for (; f < 900 && ! sp.ballistics().atFloor (kInsFloor); ++f) { for (int i = 0; i < 3; ++i) { b2.clear(); q.proc->processBlock (b2, midi); } t += 1000.0 / 30.0; sp.tickAt (t); }
            check (! sp.traceStyle() && up > kInsFloor + 20.0f && f < 900, "MUTATOR main strip (bars): the song shown, at its floor " + secs (f) + " after STOP (tails included)");
        }
    }

    // ---------------------------------------------------------------- PW: the Production Workflow Programme (owner PDF of 17 Dec 2026)
    // Checks named by the PDF item and the engineering ID (docs/engineering/PRODUCTION_WORKFLOW_REGISTER.md)
    // (Production Workflow item 1 / PG-028, CP1 review: "layout validation for every built-in effect, including all modulation tabs
    // and supported sizes") every built-in effect at every size the owner uses, with no modulator and with one on each tab
    static void fxLayoutValidation()
    {
        line ("PW1. ITEM 1 LAYOUT VALIDATION (D1): every built-in effect x every modulation tab x 1024 / 1440 / 1728 / 2056 / 2560 wide");
        using DP = prv::ui::DeviceModPanel;
        auto charsW = [] (int chars, float scale) { const float px = prv::ui::Theme::px; return (int) (px * 5.2f * chars * scale + px * 4); };
        // (M-5, owner 24 Dec 2026) three configurations: the V4 default (the focused page above the dock, no TB6 section - each effect's own
        // controls); the section opened from SONG MODULATORS (ALL SETTINGS) on that page - every effect x every tab, as before; and the earlier
        // layout (beside the panels) at 1440 x 940, kept for traceability
        enum class Mode { V4Default, OnDemand, Earlier };
        struct Case { Mode mode; juce::Point<int> size; };
        std::vector<Case> cases;
        for (auto m : { Mode::V4Default, Mode::OnDemand })
            for (auto size : { juce::Point<int> { 1024, 700 }, juce::Point<int> { 1440, 940 }, juce::Point<int> { 1728, 1117 }, juce::Point<int> { 2056, 1224 },
                               juce::Point<int> { 2560, 1440 } })
                cases.push_back ({ m, size });
        cases.push_back ({ Mode::Earlier, { 1440, 940 } });
        for (const auto& cs : cases)
        {
            const auto size = cs.size;
            const juce::ScopedValueSetter<bool> layout (prv::ui::modV4Default(), cs.mode != Mode::Earlier);
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& mx = ed.getMixer();
            auto& dp = mx.deviceModPanel();
            const juce::String sz = " (" + juce::String (size.x) + " x " + juce::String (size.y)
                                  + (cs.mode == Mode::V4Default ? ", the V4 default)" : cs.mode == Mode::OnDemand ? ", the section from SONG MODULATORS)" : ", the earlier layout)");
            const int slot = prv::instrumentSlot (0, 0);
            int layouts = 0, withMods = 0, onTop = 0, fallback = 0, shrunk = 0, bare = 0, noRoomN = 0, compactN = 0, together = 0, expandedN = 0;
            float dMin = 99.0f, dMax = 0.0f, fxMin = 99.0f, fxMax = 0.0f;
            juce::StringArray bad;
            auto fail = [&] (const juce::String& what) { if (bad.size() < 8) bad.add (what); else if (bad.size() == 8) bad.add ("..."); };
            for (int ti = 1; ti < (int) prv::FxType::Count; ++ti)
            {
                const auto t = (prv::FxType) ti;
                if (! prv::isBuiltinFx (t)) continue;
                r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (slot), t); });
                r.proc->updateMixerEffects();
                // (as the owner gets there: the instrument panel's FX key - the page with its TRACK row, macros and signal path)
                st.instrument = 0; ed.setView (PaulaProcessor::EditorState::View::Pattern); ed.refreshAll(); pump (2);
                ed.getInstruments().fxOnlyBtn.onClick(); pump (3);
                mx.openEffect (slot); pump (3);
                if (cs.mode == Mode::OnDemand) { mx.showSectionOnDemand (slot); pump (3); }
                const juce::String nm = prv::fxName (t);
                auto checkLayout = [&] (const juce::String& state)
                {
                    ++layouts;
                    const juce::String at = nm + " " + state;
                    // the effect's own controls: inside the page, apart, clear of the modulation section, the dial within D1's limits
                    std::vector<juce::Rectangle<int>> boxes;
                    const int n = (int) prv::fxParams (t).size();
                    for (int i = 0; i < n; ++i)
                    {
                        if (prv::fxParams (t)[(size_t) i].hidden) continue;
                        const bool tog = prv::fxParams (t)[(size_t) i].toggle;
                        juce::Component* c = tog ? (juce::Component*) mx.paramToggle[i].get() : (juce::Component*) mx.param[i].get();
                        if (c == nullptr || ! c->isVisible()) continue;
                        boxes.push_back (c->getBounds());
                        if (! mx.getLocalBounds().contains (c->getBounds()) || c->getBounds().isEmpty()) fail (at + ": control " + juce::String (i + 1) + " outside the page");
                        if (dp.isVisible() && c->getBounds().intersects (dp.getBounds())) fail (at + ": control " + juce::String (i + 1) + " under the modulation section");
                    }
                    for (size_t i = 0; i < boxes.size(); ++i) for (size_t j = i + 1; j < boxes.size(); ++j)
                        if (boxes[i].intersects (boxes[j])) fail (at + ": controls overlap");
                    fxMin = std::min (fxMin, mx.fxDialNow); fxMax = std::max (fxMax, mx.fxDialNow);
                    if (mx.fxDialNow > prv::ui::MixerPage::kFxDialMax + 0.01f) fail (at + ": dial over the maximum");
                    if (mx.fxDialNow < prv::ui::MixerPage::kFxDialMin - 0.01f) ++shrunk;
                    if (! dp.isVisible()) return;
                    if (! mx.getLocalBounds().contains (dp.getBounds())) fail (at + ": modulation section outside the page");
                    // the section's own parts: inside it, apart, whole
                    std::vector<juce::Component*> parts;
                    for (auto* c : dp.getChildren()) if (c->isVisible() && ! c->getBounds().isEmpty()) parts.push_back (c);
                    for (auto* c : parts)
                        if (! dp.getLocalBounds().contains (c->getBounds()))
                            fail (at + ": '" + c->getName() + "' " + c->getBounds().toString() + " outside the section " + dp.getLocalBounds().toString() + " (px "
                                  + juce::String (prv::ui::Theme::px, 2) + ", dial " + juce::String (dp.dialNow(), 1) + (dp.graphAbove() ? ", graph over" : ", graph beside")
                                  + ", " + juce::String (dp.knobNames().size()) + " knobs, " + juce::String (dp.keyNames().size()) + " keys)");
                    for (size_t i = 0; i < parts.size(); ++i) for (size_t j = i + 1; j < parts.size(); ++j)
                        if (parts[i]->getBounds().intersects (parts[j]->getBounds()))
                            fail (at + ": '" + parts[i]->getName() + "' over '" + parts[j]->getName() + "' " + parts[i]->getBounds().toString() + " / " + parts[j]->getBounds().toString());
                    for (auto* c : parts)
                        if (auto* b = dynamic_cast<prv::ui::PixButton*> (c))
                            if (c->getY() < (int) (prv::ui::Theme::px * 14) && b->getWidth() < charsW (b->getButtonText().length(), b->textScale) - 1)
                                fail (at + ": header key '" + b->getButtonText() + "' cut (" + juce::String (b->getWidth()) + " px)");
                    if (dp.modulator() >= 0 && ! dp.collapsed())
                    {
                        ++withMods;
                        const float d = dp.dialNow();
                        const bool fb = std::abs (d - prv::ui::MixerPage::fxDialUnits) < 0.01f && ! dp.graphAbove()
                                        && dp.graph().getHeight() < (int) (prv::ui::Theme::px * DP::kGraphMinH);
                        if (fb) ++fallback;
                        if (dp.graphAbove()) ++onTop;
                        dMin = std::min (dMin, d); dMax = std::max (dMax, d);
                        if (d < DP::kModDialMin - 0.01f || d > DP::kModDialMax + 0.01f) fail (at + ": mod dial " + juce::String (d, 1) + " outside its limits");
                        for (auto& kn : dp.knobNames())
                            if (auto* k = dp.knobNamed (kn); k != nullptr && k->isVisible() && std::abs (k->dialPx - d) > 0.01f) fail (at + ": knob " + kn + " not the section's size");
                        const auto g = dp.graph().getBounds();
                        if (dp.roomless() && std::getenv ("UI2_DEBUG") != nullptr)
                            std::printf ("DBG noroom %s %s: section %s, mixer %s, heightFor %d, %s\n", at.toRawUTF8(), sz.toRawUTF8(), dp.getBounds().toString().toRawUTF8(), mx.getBounds().toString().toRawUTF8(),
                                         dp.heightFor (dp.getWidth()), mx.fxLayoutTier.toRawUTF8());
                        if (dp.compactRow())
                        {
                            ++compactN;
                            if (! dp.moreKey().isVisible()) fail (at + ": one row without EXPAND");
                        }
                        if (dp.roomless()) ++noRoomN;
                        else if (! dp.graph().isVisible()) ++bare;
                        else if (! fb && (g.getWidth() < (int) (prv::ui::Theme::px * (dp.compactRow() ? DP::kGraphRowW : DP::kGraphMinW)) - 1 || g.getHeight() < (int) (prv::ui::Theme::px * DP::kGraphMinH) - 1))
                            fail (at + ": graph too small " + g.toString());
                        // (beside the knobs the graph may be as tall as their rows; over them, at most kGraphMaxH)
                        juce::Rectangle<int> ctl;
                        for (auto* c : parts) if (c != &dp.graph() && c->getY() > (int) (prv::ui::Theme::px * 14)) ctl = ctl.isEmpty() ? c->getBounds() : ctl.getUnion (c->getBounds());
                        const int most = std::max ((int) (prv::ui::Theme::px * DP::kGraphMaxH), dp.graphAbove() ? 0 : ctl.getHeight());
                        if (dp.graph().isVisible() && g.getHeight() > most + 2) fail (at + ": graph over its maximum " + g.toString());
                    }
                    // (item 1, owner option B, PW CP2 review) everything on the screen together - or EXPAND: the section on the whole FX page,
                    // all of it whole, graph included; the tab and the effect kept; nothing's value changed; "< ... CONTROLS" brings the knobs back
                    if (dp.fullyShown()) { ++together; return; }
                    const auto tab0 = dp.tab();
                    const auto slot0 = r.proc->song.mixer.slot (slot);
                    const auto mods0 = r.proc->song.mixer.mods;
                    if (dp.moreKey().isVisible()) dp.moreKey().onClick(); else dp.expandIfCramped();
                    pump (2);
                    ++expandedN;
                    const juce::String ex = at + " EXPANDED";
                    if (! mx.fxModsExpandedShown()) { fail (ex + ": did not expand"); return; }
                    if (! dp.fullyShown()) fail (ex + ": still not whole (" + juce::String (dp.compactRow() ? "one row" : dp.roomless() ? "no room" : "cramped") + ", section "
                                                 + dp.getBounds().toString() + ")");
                    if (dp.modulator() >= 0 && dp.graph().mode() != prv::ui::ModGraph::Mode::None && ! dp.graph().isVisible()) fail (ex + ": its graph not shown");
                    if (! mx.getLocalBounds().contains (dp.getBounds())) fail (ex + ": section outside the page");
                    {
                        std::vector<juce::Component*> ps;
                        for (auto* c : dp.getChildren()) if (c->isVisible() && ! c->getBounds().isEmpty()) ps.push_back (c);
                        for (auto* c : ps) if (! dp.getLocalBounds().contains (c->getBounds())) fail (ex + ": '" + c->getName() + "' outside the section");
                        for (size_t i = 0; i < ps.size(); ++i) for (size_t j = i + 1; j < ps.size(); ++j)
                            if (ps[i]->getBounds().intersects (ps[j]->getBounds())) fail (ex + ": '" + ps[i]->getName() + "' over '" + ps[j]->getName() + "'");
                    }
                    for (int i = 0; i < n; ++i) if (! mx.param[i]->getBounds().isEmpty() && mx.param[i]->isVisible() && mx.param[i]->getBounds().intersects (dp.getBounds())) fail (ex + ": a knob under the section");
                    auto& back = mx.fxBackKey();
                    if (! back.isVisible() || ! mx.getLocalBounds().contains (back.getBounds()) || back.getBounds().intersects (dp.getBounds()) || ! back.getButtonText().contains (nm))
                        fail (ex + ": no way back ('" + back.getButtonText() + "' " + back.getBounds().toString() + ")");
                    if (dp.tab() != tab0 || dp.slot() != slot) fail (ex + ": the tab or the effect changed");
                    if (! (r.proc->song.mixer.slot (slot) == slot0) || ! (r.proc->song.mixer.mods == mods0)) fail (ex + ": a value changed");
                    back.onClick(); pump (2);
                    if (mx.fxModsExpandedShown() || back.isVisible()) fail (ex + ": still expanded after '< ... CONTROLS'");
                    for (int i = 0; i < n; ++i)
                        if (! prv::fxParams (t)[(size_t) i].hidden && ! prv::fxParams (t)[(size_t) i].toggle && mx.param[i]->isVisible() && mx.param[i]->getBounds().isEmpty())
                            fail (ex + ": knob " + juce::String (i + 1) + " not back");
                    if (dp.tab() != tab0 || ! (r.proc->song.mixer.slot (slot) == slot0) || ! (r.proc->song.mixer.mods == mods0)) fail (ex + ": back - the tab or a value changed");
                };
                checkLayout ("(no modulator)");
                const auto targets = prv::deviceTargets (t);
                if (! dp.isVisible() || targets.empty()) continue;
                // (LFO 2 / ENV 2 only once there is an LFO 1 / ENV 1: each tab's modulator stays while the next is added - the section
                // with one, then with all of them - and they come off again at the end)
                const auto tabsNow = std::vector<prv::DeviceTab> (dp.tabs());
                for (auto tab : tabsNow)
                {
                    dp.selectTab (tab); pump (1);
                    if (! dp.addModulator (targets[0])) { fail (nm + ": no modulator added on tab " + juce::String (prv::deviceTabName (tab))); continue; }
                    pump (2);
                    checkLayout ("tab " + juce::String (prv::deviceTabName (tab)));
                }
                for (auto it = tabsNow.rbegin(); it != tabsNow.rend(); ++it) { dp.selectTab (*it); dp.removeModulator(); }
                pump (2);
                if (r.proc->song.mixer.mods.firstFree() != 0) fail (nm + ": modulators left behind");
            }
            line ("    " + sz + ": " + juce::String (layouts) + " layouts (" + juce::String (withMods) + " with a modulator): effect dial " + juce::String (fxMin, 1) + " - "
                  + juce::String (fxMax, 1) + " units (" + juce::String (shrunk) + " shrunk with the window), modulation dial " + juce::String (dMin, 1) + " - " + juce::String (dMax, 1)
                  + ", graph over the knobs in " + juce::String (onTop) + ", knobs without their graph in " + juce::String (bare) + ", one row + EXPAND in "
                  + juce::String (compactN) + ", no room for the knobs in " + juce::String (noRoomN) + "; whole together " + juce::String (together) + ", expanded (option B) "
                  + juce::String (expandedN));
            check (bad.isEmpty() && (cs.mode == Mode::V4Default ? layouts >= 25 && withMods == 0 : layouts > 26), "item 1: every built-in effect, with each modulation tab, laid out whole - inside the page, nothing over anything, dials and graphs within D1's limits, header keys whole; where not all fits, EXPAND shows all of it (graph included) and '< ... CONTROLS' brings the knobs back, tab and values unchanged" + sz
                   + (bad.isEmpty() ? juce::String() : ": " + bad.joinIntoString ("; ")));
        }
    }
    // (CP21, Production Workflow items 28 / 29 / 41 / 57 / 32) the instrument workflow, in POLAR (other skins: still working)
    // PW-WP1, item 38 (owner: "each window needs its own focus"): every POLAR page, clicked, then the keys that move or edit the
    // sequencer (arrows, Page, Home / End, Delete / Backspace, note letters, digits) sent the way the window's peer sends them -
    // from the page up through its parents. Nothing may reach the SEQUENCE list, the pattern's cursor or the pattern's notes from a
    // page that isn't the pattern. Each leak is printed with what moved
    static void focusSweep()
    {
        line ("PW-WP1 item 38: KEYBOARD FOCUS SWEEP - every page clicked, its keys kept from the sequencer and the pattern");
        using V = PaulaProcessor::EditorState::View;
        using K = juce::KeyPress;
        const std::vector<std::pair<V, const char*>> views = {
            { V::SampleEdit, "SAMPLE EDIT" }, { V::Browser, "BROWSER" }, { V::Params, "PARAMS" }, { V::Arrange, "ARRANGE" }, { V::Mixer, "MIXER" },
            { V::Synth, "SYNTH" }, { V::MidiOut, "MIDI OUT" }, { V::Help, "HELP" }, { V::Chords, "CHORDS" }, { V::Sample, "SAMPLE" }, { V::CvOut, "CV OUT" },
            { V::CvSources, "CV SOURCES" }, { V::Radio, "RADIO" }, { V::Break, "BREAK" }, { V::Engine, "ENGINE" }, { V::Live, "LIVE" }, { V::Visuals, "VISUALS" },
            { V::Table, "TABLE" } };
        const std::vector<std::pair<int, const char*>> keys = {
            { K::upKey, "Up" }, { K::downKey, "Down" }, { K::leftKey, "Left" }, { K::rightKey, "Right" }, { K::pageUpKey, "Page Up" }, { K::pageDownKey, "Page Down" },
            { K::homeKey, "Home" }, { K::endKey, "End" }, { K::deleteKey, "Delete" }, { K::backspaceKey, "Backspace" }, { 'z', "z (a note)" }, { 'x', "x (a note)" },
            { '1', "1" }, { K::insertKey, "Insert" } };
        int leaks = 0, tried = 0;
        for (const auto& [v, name] : views)
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
            st.editMode = true; st.seqPos = 2; st.block = song.sequence[2]; st.line = 10; st.track = 1; st.column = 0; st.instrument = 0;
            // (CV OUT's page belongs to a CV OUT instrument: one is made here, so the full run reaches the page as the section on its
            // own did - in the full run it was skipped, 18 of 19 checks)
            if (v == V::CvOut) { st.instrument = 9; ed.refreshAll(); ed.makeCvOut(); }
            ed.setView (v); ed.refreshAll(); ed.resized(); pump (5);
            if (st.view != v) { line ("  (" + juce::String (name) + ": not reachable in this rig - skipped)"); continue; }
            auto* page = ed.pageComponent();
            if (page == nullptr || ! page->isVisible()) { line ("  (" + juce::String (name) + ": no page shown - skipped)"); continue; }
            ed.focusClicks.mouseDown (mouseAt (*page, page->getLocalBounds().getCentre().toFloat()));
            pump (1);
            auto cells = [&] { uint64_t h = 1469598103934665603ull; for (const auto& b : song.blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& c = b.at (l, t); for (int x : { (int) c.note, (int) c.instr, (int) c.cmd, (int) c.param, (int) c.cmd2, (int) c.param2 }) h = (h ^ (uint64_t) (x + 1)) * 1099511628211ull; } return h; };
            const auto seq0 = song.sequence; const uint64_t cells0 = cells();
            juce::StringArray moved;
            for (const auto& [code, kname] : keys)
            {
                ++tried;
                const int p0 = st.seqPos, b0 = st.block, l0 = st.line, t0 = st.track, c0 = st.column;
                const auto sq = song.sequence; const uint64_t ce = cells();
                auto* from = page;
                if (auto* fc = juce::Component::getCurrentlyFocusedComponent(); fc != nullptr && (fc == page || page->isParentOf (fc))) from = fc;
                route (*from, K (code));
                pump (1);
                juce::String what;
                if (song.sequence != sq) what << "the SEQUENCE (" << (int) sq.size() << " -> " << (int) song.sequence.size() << " positions) ";
                if (cells() != ce) what << "the pattern's notes ";
                // (LIVE: its pads launch blocks - 1 is a pad key - that's the page's own purpose, not a leak)
                if ((st.seqPos != p0 || st.block != b0) && ! (v == V::Live && code == '1')) what << "the song position (" << p0 << " -> " << st.seqPos << ", block " << b0 << " -> " << st.block << ") ";
                if (st.line != l0 || st.track != t0 || st.column != c0) what << "the pattern's cursor (line " << l0 << " -> " << st.line << ", track " << t0 + 1 << " -> " << st.track + 1 << ") ";
                if (what.isNotEmpty()) { moved.add (juce::String (kname) + ": " + what.trim()); ++leaks; }
                if (st.view != v) { ed.setView (v); ed.refreshAll(); pump (2); }
            }
            check (moved.isEmpty(), "item 38 sweep, " + juce::String (name) + ": " + (moved.isEmpty() ? juce::String ("no key reached the sequencer or the pattern") : "LEAK - " + moved.joinIntoString ("; ")));
            juce::ignoreUnused (seq0, cells0);
        }
        line ("  sweep: " + juce::String (tried) + " key presses on " + juce::String ((int) views.size()) + " pages, " + juce::String (leaks) + " reached the sequencer or the pattern");
        // the side sections on the pattern view: SEQUENCE, ARRANGER, BLOCK, INSTRUMENTS clicked, then the same keys from the window's
        // entry - each may change its own things (a SEQUENCE position, the arrangement, a block's settings, the instrument picked) but
        // never the pattern's cursor or notes
        using F = PaulaProcessor::FocusSection;
        int sideLeaks = 0, sideTried = 0;
        for (int sec = 0; sec < 4; ++sec)
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
            st.editMode = true; st.seqPos = 2; st.block = song.sequence[2]; st.line = 10; st.track = 1; st.column = 0;
            ed.setView (V::Pattern); ed.refreshAll(); ed.resized(); pump (5);
            juce::Component* c = sec == 0 ? (juce::Component*) &ed.sequence : sec == 1 ? (juce::Component*) &ed.lane : sec == 2 ? (juce::Component*) &ed.blockPanel : &ed.instruments.listComponent();
            const char* nm = sec == 0 ? "SEQUENCE" : sec == 1 ? "ARRANGER" : sec == 2 ? "BLOCK" : "INSTRUMENTS";
            if (! c->isVisible()) { line ("  (" + juce::String (nm) + ": not shown - skipped)"); continue; }
            ed.focusClicks.mouseDown (mouseAt (*c, { 8.0f, 8.0f }));
            pump (1);
            const F want = sec == 0 ? F::Sequence : sec == 1 ? F::Arranger : sec == 2 ? F::Block : F::Instruments;
            juce::StringArray moved;
            auto cellsOf = [&] (int b) { uint64_t h = 1469598103934665603ull; if (b < 0 || b >= (int) song.blocks.size()) return h; const auto& bl = song.blocks[(size_t) b]; for (int l = 0; l < bl.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& x = bl.at (l, t); for (int y : { (int) x.note, (int) x.instr, (int) x.cmd, (int) x.param, (int) x.cmd2, (int) x.param2 }) h = (h ^ (uint64_t) (y + 1)) * 1099511628211ull; } return h; };
            for (const auto& [code, kname] : keys)
            {
                if (code == K::deleteKey || code == K::backspaceKey || code == K::insertKey) continue;   // (a section's own edits: positions, blocks)
                ++sideTried;
                const int l0 = st.line, t0 = st.track, c0 = st.column, b0 = st.block;
                const uint64_t ce = cellsOf (b0);
                ed.keyPressed (K (code)); pump (1);
                juce::String what;
                if (st.focus != want) what << "the keyboard left the section ";
                if (st.line != l0 || st.track != t0 || st.column != c0) what << "the pattern's cursor (line " << l0 << " -> " << st.line << ", track " << t0 + 1 << " -> " << st.track + 1 << ") ";
                if (cellsOf (b0) != ce) what << "the pattern's notes ";
                if (what.isNotEmpty()) { moved.add (juce::String (kname) + ": " + what.trim()); ++sideLeaks; }
                if (st.focus != want) { ed.setFocusSection (want); pump (1); }
            }
            check (moved.isEmpty(), "item 38 sweep, " + juce::String (nm) + " (with the keyboard): " + (moved.isEmpty() ? juce::String ("its keys stayed in it - the pattern's cursor and notes untouched") : "LEAK - " + moved.joinIntoString ("; ")));
        }
        line ("  sections: " + juce::String (sideTried) + " key presses on 4 sections, " + juce::String (sideLeaks) + " reached the pattern");
    }

    // ---- PW.4 C07-C10: non-contiguous CLONE IN PLACE (Cmd-click), FX entry moving along the command, Shift+Up / Down in FX1 / FX2, and
    // SELECT ALL MATCHING FX COMMANDS - each touching only what it should, each one undo step
    // (MOD-V4 B) MAP MODULATION from the right-click: a bank's LFO / ENV mapped onto the control - the mixer bank for a strip's controls and a
    // track's insert, the instrument's own bank for its synth's controls and its inserts (mixer scope never the instrument selected); one undo
    // step each; the menu then shows the source ON IT with INVERT and REMOVE; a source already moving 8 controls refuses and says so; a
    // choice (a mode) offers none
    static void modv4Map (const juce::File& out)
    {
        line ("MOD-V4 B: MAP MODULATION FROM THE RIGHT-CLICK (POLAR 1440 x 940)");
        using V = PaulaProcessor::EditorState::View;
        Rig r (22);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& mx = ed.getMixer();
        const auto savedHook = prv::ui::menuHook();
        juce::StringArray asked; juce::String title; std::function<void (int)> answer;
        prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)> f) { title = t; asked = names; answer = f; };
        auto pick = [&] (const juce::String& startsWith) { for (int i = 0; i < asked.size(); ++i) if (asked[i].startsWith (startsWith)) { if (answer) answer (i); settle(); return true; } return false; };
        // 1. track 1's PAN (a strip's control: the mixer bank)
        {
            ed.setView (V::Mixer); mx.refresh(); pump (3);
            const int u0 = pr.history.undoCount();
            asked.clear(); mx.stripPanBar (0)->onRightClick(); settle();
            const bool offered = asked.size() > 0 && asked[0].startsWith ("MAP MODULATION... (");
            const bool mapped = pick ("MAP MODULATION") && asked.size() == prv::kBankSources && pick ("LFO 2");
            const prv::ModBank* mb = prv::ui::bankOf (song, prv::kChanBank0);
            const bool route = mb != nullptr && mb->src[1].route[0].target == prv::kModStripBase + 0 && mb->src[1].route[0].param == prv::kModStripPan
                               && std::abs (mb->src[1].route[0].amount - 0.5f) < 1e-6f && pr.history.undoCount() == u0 + 1 && ed.statusText.contains ("LFO 2 OF TRACK 1 NOW MOVES TRACK 1: PAN");
            asked.clear(); mx.stripPanBar (0)->onRightClick(); settle();
            const bool shown = asked.contains ("INVERT LFO 2 (+50%)") && asked.contains ("REMOVE LFO 2 MODULATION");
            const bool inverted = pick ("INVERT LFO 2") && prv::ui::bankOf (song, prv::kChanBank0)->src[1].route[0].amount < 0.0f;
            asked.clear(); mx.stripPanBar (0)->onRightClick(); settle();
            pick ("MAP MODULATION");
            const bool marked = asked.size() > 1 && asked[1].startsWith ("LFO 2  (ON IT: -50%)");
            pr.history.undo(); pr.history.undo(); settle();
            const bool undone = prv::ui::bankOf (song, prv::kChanBank0) == nullptr;
            // a group's BALANCE, a return's VOLUME, the master's VOLUME: offered on their strips too
            bool others = true;
            for (int sIdx : { prv::ui::MixerPage::kFirstGroupStrip, prv::kMixTracks, prv::kMixTracks + prv::kReturns })
            {
                asked.clear();
                if (sIdx == prv::ui::MixerPage::kFirstGroupStrip) { mx.showGroupsView (true); mx.refresh(); pump (3); mx.stripPanBar (sIdx)->onRightClick(); }
                else { mx.showGroupsView (false); mx.refresh(); pump (3); mx.stripFader (sIdx)->onColourMenu(); }
                settle();
                others = others && asked.size() > 0 && asked[0].startsWith ("MAP MODULATION... (" + prv::ui::bankName (song, prv::kChanBank0 + (sIdx == prv::ui::MixerPage::kFirstGroupStrip ? prv::kChanBankGroup : sIdx == prv::kMixTracks ? prv::kChanBankReturn : prv::kChanBankMaster)));
            }
            mx.showGroupsView (false); mx.refresh(); pump (3);
            check (offered && mapped && route && shown && inverted && marked && undone && others,
                   "MOD-V4 B: track 1's PAN - right-click MAP MODULATION (MIXER) " + juce::String (offered ? "yes" : "NO") + ", LFO 1-5 / ENV 1-4 offered and LFO 2 mapped (+50%, one undo step, said) "
                   + (mapped && route ? "yes" : "NO") + "; the menu then shows INVERT / REMOVE " + (shown ? "yes" : "NO") + ", INVERT " + (inverted ? "yes" : "NO") + ", ON IT marked "
                   + (marked ? "yes" : "NO") + "; undone (no bank again) " + (undone ? "yes" : "NO") + "; a group's BALANCE, a return's and the master's VOLUME offer it too " + (others ? "yes" : "NO"));
        }
        // 2. an effect on instrument 01's insert 1: the instrument's bank (the route bound to the effect); the mixer bank untouched
        {
            const int sl = prv::instrumentSlot (0, 0);
            pr.withLock ([&] { prv::initFxSlot (song.mixer.slot (sl), prv::FxType::Drive); });
            ed.refreshAll(); ed.setView (V::Mixer); mx.openInstrumentFx (0, 0); mx.refresh(); pump (5);
            const int u0 = pr.history.undoCount();
            asked.clear();
            if (auto* k = mx.fxParamKnob (0)) if (k->onRightClick) k->onRightClick();
            settle();
            const bool scope = asked.size() > 0 && asked[0].startsWith ("MAP MODULATION... (INSTRUMENT 01");
            const bool mapped = pick ("MAP MODULATION") && pick ("ENV 1");
            const auto* ib = song.instruments[0].bank.get();
            const bool ok = mapped && ib != nullptr && ib->src[prv::kBankEnv0].route[0].target == sl && ib->src[prv::kBankEnv0].route[0].param == 0
                            && ib->src[prv::kBankEnv0].route[0].fxId == song.mixer.slot (sl).fxId && ! song.mixer.bank && pr.history.undoCount() == u0 + 1;
            mx.tick(); pump (3);
            auto* k0 = mx.fxParamKnob (0);
            const bool ring = k0 != nullptr && k0->modLo >= 0.0f && k0->modHi > k0->modLo;   // (ENV 1: unipolar, +50% from its setting)
            snapTo (ed, out, "modv4_map_fx_knob_1440.png");
            check (scope && ok && ring, "MOD-V4 B: an effect on instrument 01's insert - MAP MODULATION in the instrument's scope " + juce::String (scope ? "yes" : "NO")
                   + "; ENV 1 mapped in its own bank, bound to the effect, the mixer bank untouched, one undo step " + (ok ? "yes" : "NO") + "; its knob shows the reach "
                   + (ring ? "yes" : "NO") + " (" + ed.statusText + ")");
        }
        // 3. a built-in synth (SUB on 02): a continuous control offers it (its bank), a choice (MODE) doesn't; a source with 8 routes refuses
        {
            pr.withLock ([&] { prv::makeBuiltin (song.instruments[1], prv::kSubKey); });
            pr.editorState.instrument = 1; ed.setView (V::Engine); pump (5);
            const auto& ps = prv::builtinParams (prv::kSubKey);
            int shape = -1, mode = -1;
            for (int i = 0; i < (int) ps.size(); ++i) { if (shape < 0 && juce::String (ps[(size_t) i].name) == "SHAPE") shape = i; if (mode < 0 && juce::String (ps[(size_t) i].name) == "MODE") mode = i; }
            asked.clear(); ed.getEnginePage().knobMenu (shape); settle();
            const bool cont = asked.size() > 0 && asked[0].startsWith ("MAP MODULATION... (INSTRUMENT 02");
            const bool mapped = pick ("MAP MODULATION") && pick ("LFO 1");
            asked.clear(); ed.getEnginePage().knobMenu (mode); settle();
            const bool noChoice = asked.size() > 0 && ! asked[0].startsWith ("MAP MODULATION");
            // a choice refused through the edit itself too; LFO 1 moving 8 controls of 02 already: a ninth is refused, said
            juce::String saidChoice;
            const bool choiceRefused = ! prv::ui::mapBankSource (pr, 1, 0, prv::kAutoInstrumentBase + 1, mode, 0.2f, "MODE", &saidChoice) && saidChoice.contains ("CHOICE");
            std::vector<int> cont8;
            for (int i = 0; i < (int) ps.size() && (int) cont8.size() < prv::kModRoutes; ++i) if (i != shape && ps[(size_t) i].kind != 3) cont8.push_back (i);
            for (size_t k = 0; k + 1 < cont8.size(); ++k) prv::ui::mapBankSource (pr, 1, 0, prv::kAutoInstrumentBase + 1, cont8[k], 0.2f, "X");
            juce::String said;
            const bool refused = choiceRefused && ! prv::ui::mapBankSource (pr, 1, 0, prv::kAutoInstrumentBase + 1, cont8.back(), 0.2f, "Y", &said) && said.contains ("MOVES 8 CONTROLS ALREADY");
            const auto* ib = song.instruments[1].bank.get();
            const bool first = ib != nullptr && ib->src[0].route[0].target == prv::kAutoInstrumentBase + 1 && ib->src[0].route[0].param == shape;
            ed.getEnginePage().tick(); pump (3);
            auto* sk = ed.getEnginePage().sliderFor (shape);
            const bool ring = sk != nullptr && sk->modLo >= 0.0f && sk->modHi > sk->modLo && sk->modNow < -1.5f;   // (LFO 1 +50%, both ways; stopped: no live marker)
            snapTo (ed, out, "modv4_map_synth_knob_1440.png");
            check (cont && mapped && first && noChoice && refused && ring, "MOD-V4 B: SUB's SHAPE - MAP MODULATION (INSTRUMENT 02) " + juce::String (cont ? "yes" : "NO") + ", LFO 1 mapped in its bank "
                   + (mapped && first ? "yes" : "NO") + "; MODE (a choice) offers none " + (noChoice ? "yes" : "NO") + "; a ninth route on LFO 1 refused and said " + (refused ? "yes" : "NO")
                   + "; SHAPE's knob shows the reach (no live marker while stopped) " + (ring ? "yes" : "NO"));
        }
        // 4. (M-1 / M-5, owner 24 Dec 2026: the V4 interface is POLAR's default) the dock, fixed: the instrument's FX page opens focused (the panels
        //    give it their room, back on leaving), the instrument's bank along the bottom, the TB6 device section folded away - its tabs (a source
        //    with routes lit), the source's knobs, the controls it moves with their amounts; each edit one undo step; the right-click offers no
        //    SHOW / HIDE for an instrument's control (the dock can't be hidden)
        {
            const juce::String savedPref = prv::prefs().getValue ("modDock");
            ed.setView (V::Mixer); mx.openInstrumentFx (0, 0); mx.refresh(); ed.resized(); pump (5);
            snapTo (ed, out, "modv4_dock_fixed_1440.png");
            asked.clear();
            if (auto* k = mx.fxParamKnob (0)) if (k->onRightClick) k->onRightClick();
            settle();
            auto& dk = ed.bankDock;
            auto anyStarts = [&] (const juce::String& w) { for (const auto& a : asked) if (a.startsWith (w)) return true; return false; };
            const bool offered = dk.isVisible() && dk.bank() == 0 && ! anyStarts ("SHOW THE MODULATION DOCK") && ! anyStarts ("HIDE THE MODULATION DOCK") && ! anyStarts ("A NEW ")
                                 && ! mx.deviceModPanel().isVisible();   // (fixed, no dock line; the TB6 section and its "A NEW LFO MOVES IT" folded away)
            if (title.isNotEmpty() && answer) answer (-1);
            ed.resized(); pump (5);
            const bool focused = dk.isVisible() && dk.bank() == 0 && ! ed.sequence.isVisible() && ! ed.instruments.isVisible()
                                 && dk.getBottom() <= ed.getHeight() && dk.getWidth() > ed.getWidth() / 2 && mx.getBounds().getBottom() <= dk.getY();
            dk.selectSource (prv::kBankEnv0); pump (3);   // (ENV 1: the DRIVE route from part 2)
            const bool tabs = dk.tabNames().size() == prv::kBankSources && dk.tabNames()[0] == "LFO 1" && dk.tabNames()[prv::kBankDraw0] == "DRAW 1" && dk.tabNames()[prv::kBankSources - 1] == "ENV 8" && dk.tabMarked (prv::kBankEnv0) && ! dk.tabMarked (1);
            const bool routeShown = dk.routeNames().size() == 1 && dk.routeNames()[0].contains ("DRIVE") && dk.fieldNames().contains ("ATTACK");
            const int u0 = pr.history.undoCount();
            bool amountOk = false, knobOk = false;
            if (auto* a = dk.routeAmount (0)) { a->setValue (0.25f, true); settle(); amountOk = std::abs (song.instruments[0].bank.get()->src[prv::kBankEnv0].route[0].amount + 0.5f) < 1e-4f; }
            int attackIdx = -1;
            { const auto& ps = prv::modParams (song.instruments[0].bank.get()->src[prv::kBankEnv0].source); for (int i = 0; i < (int) ps.size(); ++i) if (ps[(size_t) i].name == "ATTACK") attackIdx = i; }
            if (auto* at = dk.field ("ATTACK")) { at->setValue (0.7f, true); settle(); knobOk = attackIdx >= 0 && std::abs (song.instruments[0].bank.get()->src[prv::kBankEnv0].p[attackIdx] - 0.7f) < 1e-4f; }
            const bool steps = pr.history.undoCount() >= u0 + 2;
            // an LFO's switches and SHAPE are keys: SHAPE picked from its menu, SYNC flipped
            dk.selectSource (0); pump (2);
            bool keysOk = dk.fieldNames().contains ("SHAPE") && dk.fieldNames().contains ("RATE MODE") && dk.fieldNames().contains ("TRIGGER") && dk.field ("SHAPE")->kind == prv::ui::DockField::Kind::Choice;   // (PW.6: choices, by name)
            dk.pickShape (4); pump (2);
            const auto* lb = song.instruments[0].bank.get();
            keysOk = keysOk && lb != nullptr && std::abs (lb->src[0].p[0] - 0.8f) < 1e-5f && dk.field ("SHAPE")->shown() == juce::String (prv::modWaveShapeName (4)).toUpperCase();
            const float sync0 = lb != nullptr ? lb->src[0].p[2] : -1.0f;
            if (auto* sk = dk.field ("RATE MODE")) { asked.clear(); sk->triggerClick(); settle(); if (answer) { int at = -1; for (int i = 0; i < asked.size(); ++i) if (asked[i].startsWith (sync0 > 0.5f ? "HZ" : "SYNC")) at = i; answer (at); settle(); } }
            keysOk = keysOk && std::abs (song.instruments[0].bank.get()->src[0].p[2] - sync0) > 0.5f;
            dk.selectSource (prv::kBankEnv0); pump (2);
            snapTo (ed, out, "modv4_dock_after_1440.png");
            // the ring: with LFO 3 picked in the dock, a press on DRIVE's ring dragged up maps LFO 3 and sets its depth (one undo step for the
            // drag); a press on the dial's centre turns the value as before
            bool ringMaps = false, centreTurns = false;
            if (auto* kn = mx.fxParamKnob (0))
            {
                dk.selectSource (2); pump (2);
                juce::Point<float> ringPt, sum; int nRing = 0;
                for (float y = 0; y < (float) kn->getHeight(); y += 1.0f)
                    for (float x = 0; x < (float) kn->getWidth(); x += 1.0f)
                        if (kn->inRing ({ x, y })) { if (nRing == 0) ringPt = { x, y }; sum += juce::Point<float> (x, y); ++nRing; }
                const auto centre = nRing > 0 ? sum / (float) nRing : juce::Point<float>();
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                auto drag = [&] (juce::Point<float> down, float dy)
                {
                    const auto now = juce::Time::getCurrentTime();
                    const juce::Point<float> at (down.x, down.y - dy);
                    kn->mouseDown (juce::MouseEvent (src, down, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, kn, kn, now, down, now, 1, false));
                    kn->mouseDrag (juce::MouseEvent (src, at, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, kn, kn, now, down, now, 1, true));
                    kn->mouseDrag (juce::MouseEvent (src, { at.x, at.y - 1.0f }, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, kn, kn, now, down, now, 1, true));
                    kn->mouseUp (juce::MouseEvent (src, at, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, kn, kn, now, down, now, 1, true));
                    settle();
                };
                const float v0 = song.mixer.slot (prv::instrumentSlot (0, 0)).p[0];
                const int uR = pr.history.undoCount();
                drag (ringPt, prv::ui::Theme::px * 15.0f);   // (about +20%)
                const auto on = prv::ui::bankRoutesOn (song, 0, prv::instrumentSlot (0, 0), 0);
                float a3 = 0; bool has3 = false;
                for (const auto& o : on) if (o.source == 2) { a3 = o.amount; has3 = true; }
                ringMaps = nRing > 0 && has3 && a3 > 0.15f && a3 < 0.30f && pr.history.undoCount() == uR + 1 && std::abs (song.mixer.slot (prv::instrumentSlot (0, 0)).p[0] - v0) < 1e-6f;
                drag (centre, prv::ui::Theme::px * 15.0f);
                centreTurns = std::abs (song.mixer.slot (prv::instrumentSlot (0, 0)).p[0] - v0) > 0.05f;
            }
            ed.setView (V::Pattern); ed.resized(); pump (5);
            const bool restored = ! dk.isVisible() && ed.sequence.isVisible() && ed.instruments.isVisible();
            ed.setView (V::Mixer); mx.openInstrumentFx (0, 0); mx.refresh(); ed.resized(); pump (5);
            asked.clear();
            if (auto* k = mx.fxParamKnob (0)) if (k->onRightClick) k->onRightClick();
            settle();
            const bool hidden = ! anyStarts ("HIDE THE MODULATION DOCK") && dk.isVisible() && dk.bank() == 0;   // (M-5: back on the page, the dock is there again - fixed)
            // the normal mixer: no dock under it, the faders' travel as before; MIXER MODULATION opens from the MODULATION page's key
            ed.setView (V::Mixer); mx.showStrips(); mx.refresh(); ed.resized(); pump (5);
            const bool normalMixer = ! dk.isVisible() && ! ed.mixerModulationOpen();
            mx.showMods(); mx.refresh(); pump (3);
            mx.modPageView().mixerModBtn.triggerClick(); settle(); ed.resized(); pump (5);
            const bool fromModPage = ed.mixerModulationOpen() && dk.isVisible() && prv::ui::isChannelBank (dk.bank()) && mx.stripsShown() && dk.closeBtn.isVisible();   // (PW.6: a channel's own)
            dk.closeBtn.triggerClick(); settle(); ed.resized(); pump (3);
            const bool closedAgain = ! ed.mixerModulationOpen() && ! dk.isVisible();
            check (normalMixer && fromModPage && closedAgain, "M-5: the normal mixer has no dock " + juce::String (normalMixer ? "yes" : "NO") + "; the MODULATION page's MIXER MODULATION opens the mixer's bank under the strips (CLOSE shown) "
                   + (fromModPage ? "yes" : "NO") + "; CLOSE: the mixer as it was " + (closedAgain ? "yes" : "NO"));
            // MIXER MODULATION: the dock under the whole mixer holds the mixer's bank; a mixer ENV says and sets what triggers it
            prv::ui::dockShowHook() (prv::kChanBank0, true); ed.setView (V::Mixer); mx.showStrips(); mx.refresh(); ed.resized(); pump (5);
            prv::ui::mapBankSource (pr, prv::kChanBank0, 1, prv::kModStripBase + 0, prv::kModStripPan, 0.4f, "TRACK 1: PAN");
            dk.selectSource (1); pump (3);
            const bool mixerDock = dk.isVisible() && dk.bank() == prv::kChanBank0 && dk.routeNames().contains ("TRACK 1: PAN") && mx.getBounds().getBottom() <= dk.getY();
            dk.selectSource (prv::kBankEnv0); pump (3);
            const juce::String was = dk.triggerText();
            const bool trig0 = was == "TRACK 1";   // (PW.6: a track's own ENV starts from its own notes)
            dk.setTriggerTrack (1); pump (2);
            const bool trigTrack = dk.triggerText() == "TRACK 2";
            dk.setTriggerInstrument (0); pump (2);
            const bool trigInst = dk.triggerText() == "INSTRUMENT 01" && prv::ui::bankOf (song, prv::kChanBank0)->src[prv::kBankEnv0].x.notesInstr == 0;
            // a fader's modulation handle: with LFO 4 picked, a press on track 2's handle dragged up sets LFO 4's depth on its VOLUME; the reach is
            // then drawn beside the fader
            prv::ui::dockFollowHook() (prv::kChanBank0 + 1);   // (touching track 2's strip)
            dk.selectSource (3); mx.tickStripsNow(); pump (3);
            bool handleOk = false;
            if (auto* fm = mx.stripFader (1))
            {
                const auto ha = fm->modHandleArea();
                const auto down = juce::Point<float> (ha.getCentreX(), ha.getCentreY());
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                const auto now = juce::Time::getCurrentTime();
                const float dbBefore = fm->db;
                const bool shown = fm->modHandle;
                fm->mouseDown (juce::MouseEvent (src, down, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, fm, fm, now, down, now, 1, false));
                const juce::Point<float> up (down.x, down.y - prv::ui::Theme::px * 15.0f);
                fm->mouseDrag (juce::MouseEvent (src, up, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, fm, fm, now, down, now, 1, true));
                fm->mouseUp (juce::MouseEvent (src, up, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, fm, fm, now, down, now, 1, true));
                settle(); mx.tickStripsNow(); pump (3);
                float a = 0; bool on = false;
                for (const auto& o : prv::ui::bankRoutesOn (song, prv::kChanBank0 + 1, prv::kModStripBase + 1, 0)) if (o.source == 3) { a = o.amount; on = true; }
                handleOk = shown && on && a > 0.15f && a < 0.3f && std::abs (fm->db - dbBefore) < 1e-6f && fm->modLo >= 0.0f && fm->modHi > fm->modLo;
                if (! handleOk) line ("     (handle shown " + juce::String ((int) shown) + ", mapped " + juce::String ((int) on) + " " + juce::String (a, 3) + ", db " + juce::String (dbBefore, 2) + " -> " + juce::String (fm->db, 2)
                                      + ", reach " + juce::String (fm->modLo, 3) + " .. " + juce::String (fm->modHi, 3) + ", area " + ha.toString() + ")");
            }
            snapTo (ed, out, "modv4_mixer_dock_1440.png");
            check (handleOk, "MOD-V4 B: a fader's modulation handle - track 2's dragged sets the dock's LFO 4 depth on its VOLUME (the fader untouched) and the reach is drawn beside it "
                   + juce::String (handleOk ? "yes" : "NO"));
            prv::ui::dockShowHook() (prv::ui::kMixerBank, false); ed.resized(); pump (3);
            check (mixerDock && trig0 && trigTrack && trigInst, "MOD-V4 B: MIXER MODULATION - track 1's bank in the dock under the mixer, TRACK 1: PAN listed " + juce::String (mixerDock ? "yes" : "NO")
                   + "; a channel ENV's trigger (" + was + ") -> TRACK 2 -> INSTRUMENT 01 " + (trig0 && trigTrack && trigInst ? "yes" : "NO"));
            // the overview on the MODULATION page: every bank moving something with its sources and targets; OPEN goes to its dock
            ed.setView (V::Mixer); mx.showMods(); mx.refresh(); pump (3);
            auto& mpg = mx.modPageView();
            mpg.showOverview (true); pump (3);
            const auto* ov = mpg.overviewView();
            auto hasLine = [&] (const juce::String& a, const juce::String& b) { if (ov) for (const auto& l : ov->lines()) if (l.text.contains (a) && l.text.contains (b)) return true; return false; };
            const bool listed = ov != nullptr && hasLine ("TRACK 1", "") && hasLine ("LFO 2:", "TRACK 1: PAN") && hasLine ("INSTRUMENT 01", "") && hasLine ("ENV 1:", "DRIVE")
                                && hasLine ("INSTRUMENT 02", "") && hasLine ("LFO 1:", "SUB: SHAPE");
            snapTo (ed, out, "modv4_overview_1440.png");
            bool opened = false;
            if (ov != nullptr) if (auto* ok2 = ov->openKey (1)) { ok2->triggerClick(); settle(); ed.resized(); pump (5); opened = pr.editorState.view == V::Engine && pr.editorState.instrument == 1 && dk.isVisible() && dk.bank() == 1; }
            ed.setView (V::Mixer); mx.showMods(); mx.refresh(); pump (3);
            check (listed && opened, "MOD-V4 B: the MODULATION page's OVERVIEW - the mixer's and instruments 01 / 02's banks with their sources and targets " + juce::String (listed ? "yes" : "NO")
                   + "; OPEN on 02 goes to its EDIT page with its bank in the dock " + (opened ? "yes" : "NO"));
            mpg.showOverview (false);
            prv::ui::dockShowHook() (prv::ui::kMixerBank, false); ed.resized(); pump (3);
            if (savedPref.isEmpty()) prv::prefs().removeValue ("modDock"); else prv::prefs().setValue ("modDock", savedPref);
            prv::prefs().saveIfNeeded();
            check (ringMaps && centreTurns, "MOD-V4 B: the ring - a drag on DRIVE's ring maps the dock's LFO 3 and sets its depth (one undo step, the value untouched) "
                   + juce::String (ringMaps ? "yes" : "NO") + "; a drag on the dial's centre turns the value " + (centreTurns ? "yes" : "NO"));
            check (offered && focused && tabs && routeShown && amountOk && knobOk && steps && keysOk && restored && hidden,
                   "M-5: the dock fixed on instrument 01's FX page - no SHOW / HIDE line, the TB6 section and its A NEW ... MOVES IT folded away " + juce::String (offered ? "yes" : "NO") + "; the page focused with instrument 01's bank along the bottom " + (focused ? "yes" : "NO")
                   + "; LFO 1-5 / ENV 1-4, ENV 1 lit " + (tabs ? "yes" : "NO") + "; ENV 1's knobs and its DRIVE route shown " + (routeShown ? "yes" : "NO") + "; its amount (-50%) "
                   + (amountOk ? "yes" : "NO") + " and ATTACK edited " + (knobOk ? "yes" : "NO") + " as undo steps " + (steps ? "yes" : "NO") + "; an LFO's SHAPE / SYNC / RETRIG keys work "
                   + (keysOk ? "yes" : "NO") + "; leaving the page brings the panels back "
                   + (restored ? "yes" : "NO") + "; back on the page the dock is there again, no HIDE offered " + (hidden ? "yes" : "NO"));
        }
        // 5. every other eligible control: an EQ point (instrument 01's own EQ: its bank; track 1's: the mixer's), a track's fader with its
        //    automation lane, the instrument list's OUT, PARAMS' VOL / OUT / PAN
        {
            ed.setView (V::Mixer); mx.openChannel (0); mx.refresh(); pump (3);
            auto& eg = mx.eqGraphView();
            eg.setTrack (0);
            pr.withLock ([&] { song.mixer.ch[0].eq = prv::ChannelEq {}; song.mixer.ch[0].eq.add (1000.0f, 3.0f); song.instruments[0].eq = prv::ChannelEq {}; song.instruments[0].eq.add (500.0f, -2.0f); });
            asked.clear(); eg.showPointMenu (0); settle();
            const bool trackEq = pick ("MAP GAIN MODULATION... (TRACK 1") && pick ("LFO 4") && prv::ui::bankOf (song, prv::kChanBank0) != nullptr && [&] { for (const auto& rt : prv::ui::bankOf (song, prv::kChanBank0)->src[3].route) if (rt.valid() && rt.target == prv::kModEqBase + 0 && rt.param == 1) return true; return false; }();
            eg.setInstrument (0);
            asked.clear(); eg.showPointMenu (0); settle();
            const bool instEq = pick ("MAP FREQ MODULATION... (INSTRUMENT 01") && pick ("LFO 5") && [&] { for (const auto& rt : song.instruments[0].bank.get()->src[4].route) if (rt.valid() && rt.target == prv::kModEqInstBase + 0 && rt.param == 0) return true; return false; }();
            mx.showStrips(); mx.refresh(); pump (3);
            asked.clear(); mx.stripFader (0)->onColourMenu(); settle();
            const bool faderLane = asked.contains ("AUTOMATE (DRAW ITS ENVELOPE)") && asked[0].startsWith ("MAP MODULATION");
            pr.editorState.instrument = 0; ed.setView (V::Pattern); pump (3);
            asked.clear(); if (ed.instruments.vol.onRightClick) ed.instruments.vol.onRightClick(); settle();
            const bool listOut = asked.size() > 0 && asked[0].startsWith ("MAP MODULATION... (INSTRUMENT 01");
            auto& us = ed.getParams().utilityStrip();
            asked.clear(); if (us.vol.onRightClick) us.vol.onRightClick(); settle();
            const bool volMap = pick ("MAP MODULATION") && pick ("ENV 2") && [&] { for (const auto& rt : song.instruments[0].bank.get()->src[prv::kBankEnv0 + 1].route) if (rt.valid() && rt.target == prv::kModInstStripBase + 0 && rt.param == 0) return true; return false; }();
            check (trackEq && instEq && faderLane && listOut && volMap, "MOD-V4 B: an EQ point's GAIN (track 1, its own bank) " + juce::String (trackEq ? "yes" : "NO") + " and FREQ (instrument 01's own EQ, its bank) "
                   + (instEq ? "yes" : "NO") + "; a track fader: MAP MODULATION and AUTOMATE " + (faderLane ? "yes" : "NO") + "; the list's OUT " + (listOut ? "yes" : "NO") + "; PARAMS' VOL (ENV 2 mapped) " + (volMap ? "yes" : "NO"));
        }
        // 6. (MOD-V4 C) a hosted plug-in's parameter is named by its ID: PRV FX A on instrument 01's insert - LFO 2 mapped on its TONE carries
        //    "tone"; the index put wrong is found again by the ID; an ID the plug-in hasn't got is kept, marked missing (moving nothing) and listed
        {
            prv_test::addTestPlugins (pr.pluginHost, { { "PRV FX A", false, 480, 220, false } });
            pr.editorState.instrument = 0; ed.refreshAll(); ed.resized(); pump (3);
            ed.instruments.fxOnlyBtn.onClick(); pump (5);
            mx.fxTabBtn[2].onClick(); pump (3);
            chooseTestEffect (mx, "PRV FX A"); pump (10);
            const int sl = mx.effectSlot();
            auto* inst = pr.hostedInstanceFor (sl);
            juce::String said;
            const bool mapped = inst != nullptr && prv::ui::mapBankSource (pr, 0, 1, sl, 1, 0.3f, "PRV FX A: TONE", &said);
            auto routeOn = [&] () -> prv::ModRoute* { if (auto* b = song.instruments[0].bank.get()) for (auto& rt : b->src[1].route) if (rt.valid() && rt.target == sl) return &rt; return nullptr; };
            auto* rt = routeOn();
            const bool idKept = rt != nullptr && rt->paramId == "tone" && rt->param == 1;
            if (rt != nullptr) pr.withLock ([&] { rt->param = 0; });   // (as if the plug-in had renumbered its parameters)
            pr.resolveHostedRoutes();
            const bool refound = rt != nullptr && rt->param == 1 && ! rt->missing;
            if (rt != nullptr) pr.withLock ([&] { rt->paramId = "no-such-parameter"; });
            const auto gone = pr.resolveHostedRoutes();
            const bool missing = rt != nullptr && rt->missing && gone.size() == 1 && gone[0].contains ("NO PARAMETER no-such-parameter");
            ed.setView (V::Mixer); mx.showMods(); mx.refresh(); pump (3);
            auto& mpg = mx.modPageView(); mpg.showOverview (true); pump (3);
            bool listed = false;
            if (auto* ov = mpg.overviewView()) for (const auto& l : ov->lines()) listed = listed || l.text.contains ("MISSING HOSTED PARAMETERS");
            mpg.showOverview (false);
            check (mapped && idKept && refound && missing && listed, "MOD-V4 C: a hosted parameter by its ID - LFO 2 on PRV FX A's TONE carries \"tone\" " + juce::String (mapped && idKept ? "yes" : "NO")
                   + "; a wrong index found again by the ID " + (refound ? "yes" : "NO") + "; an ID it hasn't got kept, marked missing and said " + (missing ? "yes" : "NO")
                   + "; listed in the overview " + (listed ? "yes" : "NO"));
        }
        prv::ui::menuHook() = savedHook;
    }
    // (Production Workflow item 24, option A - owner, 23 Dec 2026) MUTE / UNMUTE: Cmd+Shift+U on a highlight mutes its notes (pitch kept, the top
    // bit set; an OFF untouched) as one undo step, again unmutes; the single note's right-click item; transpose moves a muted note's pitch and
    // keeps it muted; drawn dimmed and struck through
    static void mute24 (const juce::File& out)
    {
        line ("ITEM 24: MUTE / UNMUTE NOTES (POLAR 1440 x 940)");
        using V = PaulaProcessor::EditorState::View;
        using K = juce::KeyPress; using MK = juce::ModifierKeys;
        Rig r (22);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& pe = ed.pattern; auto& st = pr.editorState;
        ed.setView (V::Pattern); pump (2);
        const int T = 6, gpt = pe.groupsPerTrack();
        auto& b = song.blocks[0];
        pr.withLock ([&] { for (int l = 0; l < b.lines; ++l) b.at (l, T) = prv::Cell {}; b.at (0, T) = { 37, 1, 0xC, 0x20 }; b.at (2, T) = { 49, 1, 0, 0 }; b.at (3, T) = { prv::kNoteOff, 0, 0, 0 }; });
        ed.refreshAll(); pump (2);
        pe.selectRange (0, 3, T, 0, T, gpt - 1); pump (1);
        const int u0 = pr.history.undoCount();
        ed.keyPressed (K ('u', MK (MK::commandModifier | MK::shiftModifier), 0)); settle();
        const bool muted = b.at (0, T).note == 37 + prv::kNoteMuted && b.at (2, T).note == 49 + prv::kNoteMuted && b.at (3, T).note == prv::kNoteOff && b.at (0, T).cmd == 0xC
                           && pr.history.undoCount() == u0 + 1 && ed.statusText.startsWith ("2 NOTES MUTED");
        snapTo (ed, out, "item24_muted_1440.png");
        const int moved = pe.transposeSelection (12);
        const bool transposed = moved == 2 && b.at (0, T).note == 49 + prv::kNoteMuted && b.at (2, T).note == 61 + prv::kNoteMuted;
        pe.transposeSelection (-12);
        ed.keyPressed (K ('u', MK (MK::commandModifier | MK::shiftModifier), 0)); settle();
        const bool unmuted = b.at (0, T).note == 37 && b.at (2, T).note == 49 && ed.statusText.startsWith ("2 NOTES UNMUTED");
        pr.history.undo(); pr.history.undo(); pr.history.undo(); pr.history.undo(); ed.refreshAll(); pump (2);
        const bool undone = b.at (0, T).note == 37 && b.at (2, T).note == 49;
        // the single note: its right-click offers MUTE THIS NOTE, then UNMUTE THIS NOTE
        pe.clearSelection(); st.line = 2; st.track = T; st.column = 0; ed.refreshAll(); pump (1);
        const auto said = pe.muteNotes();
        const bool single = b.at (2, T).muted() && b.at (0, T).note == 37 && said.startsWith ("1 NOTE MUTED");
        pe.muteNotes();
        const bool singleBack = b.at (2, T).note == 49;
        check (muted && transposed && unmuted && undone, "ITEM 24: Cmd+Shift+U on a highlight - its two notes muted (pitch kept, the OFF and the commands untouched), one undo step " + juce::String (muted ? "yes" : "NO")
               + "; TRANSPOSE moves a muted note and keeps it muted " + (transposed ? "yes" : "NO") + "; again: unmuted " + (unmuted ? "yes" : "NO") + "; undone " + (undone ? "yes" : "NO"));
        check (single && singleBack, "ITEM 24: the note under the cursor muted and unmuted (the right-click's MUTE / UNMUTE THIS NOTE) " + juce::String (single && singleBack ? "yes" : "NO (" + said + ")"));
        pr.withLock ([&] { for (int l = 0; l < b.lines; ++l) b.at (l, T) = prv::Cell {}; });
    }
    // (Production Workflow item 27, option 1 - owner, 23 Dec 2026) TRIPLETS on one lane's highlight: the notes in order onto l0 + k x span / 3,
    // each on its nearest line with Mxx (M2B late, MAB early for thirds); a note with its own timing (EDx) left where it is; one undo step;
    // refused with nothing changed: two lanes, a destination holding another note, too few lines; the menu's 3 IN 8
    static void triplets27 (const juce::File& out)
    {
        line ("ITEM 27: TRIPLETS ON ONE LANE'S HIGHLIGHT (POLAR 1440 x 940)");
        using V = PaulaProcessor::EditorState::View;
        Rig r (22);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& pe = ed.pattern;
        ed.setView (V::Pattern); pump (2);
        const int T = 6, gpt = pe.groupsPerTrack();
        const uint8_t kM = prv::cmdLetter ('M');
        auto& b = song.blocks[0];
        auto put = [&] (std::initializer_list<int> lines, int edLine = -1)
        {
            pr.withLock ([&]
            {
                for (int l = 0; l < b.lines; ++l) b.at (l, T) = prv::Cell {};
                for (int l : lines) { auto& c = b.at (l, T); c.note = 49; c.instr = 1; }
                if (edLine >= 0) { auto& c = b.at (edLine, T); c.note = 51; c.instr = 1; c.cmd = 0xE; c.param = 0xD2; }
            });
            ed.refreshAll(); pump (2);
        };
        auto sel = [&] (int l0, int l1, int t0, int t1) { pe.selectRange (l0, l1, t0, 0, t1, gpt - 1); pump (1); };
        // 1. four notes on lines 0-3 and an EDx note on line 6, highlighted 0-11: 0, 1 + M2B, 3 + MAB, 4; the EDx note stays
        put ({ 0, 1, 2, 3 }, 6);
        const auto before = b; const int u0 = pr.history.undoCount();
        sel (0, 11, T, T);
        const auto said = pe.tripletsSelection (4);
        auto cellOk = [&] (int l, uint8_t note, uint8_t mp) { const auto& c = b.at (l, T); return c.note == note && (mp == 0 ? c.fx1Empty() : (c.cmd == kM && c.param == mp)); };
        const bool placed = cellOk (0, 49, 0) && cellOk (1, 49, 0x2B) && b.at (2, T).isEmpty() && cellOk (3, 49, 0xAB) && cellOk (4, 49, 0) && b.at (6, T).note == 51 && b.at (6, T).param == 0xD2
                            && pr.history.undoCount() == u0 + 1 && said.contains ("1 WITH A TIMING OF THEIR OWN");
        snapTo (ed, out, "item27_triplets_1440.png");
        pr.history.undo(); ed.refreshAll(); pump (2);
        bool undone = true; for (int l = 0; l < b.lines; ++l) undone = undone && b.at (l, T) == before.at (l, T);
        // 2. refused, nothing changed: two lanes; a note in the way (line 4 outside the highlight 0-3); too few lines (the block's end)
        sel (0, 11, T, T + 1);
        const bool twoLanes = pe.tripletsSelection (4).contains ("ONE LANE ONLY");
        put ({ 0, 1, 2, 3, 4 });
        const auto before2 = b;
        sel (0, 3, T, T);
        const bool blocked = pe.tripletsSelection (4).contains ("LINE 4 HAS ANOTHER NOTE");
        bool same2 = true; for (int l = 0; l < b.lines; ++l) same2 = same2 && b.at (l, T) == before2.at (l, T);
        put ({ b.lines - 3, b.lines - 2, b.lines - 1 });
        sel (b.lines - 3, b.lines - 1, T, T);
        const bool tooFew = pe.tripletsSelection (16).contains ("MORE THAN THE BLOCK HAS");
        // 3. the menu: TRIPLETS... > 3 IN 8 LINES on notes 0, 1, 2: lines 0, 3 + MAB (2.667 -> 3, early 43), 5 + M2B (5.333 -> 5, late 43)
        put ({ 0, 1, 2 });
        sel (0, 7, T, T);
        ed.askTriplets(); pump (2);
        const bool asked = ed.getChoice().isVisible() && ed.getChoice().getTitle().startsWith ("TRIPLETS");
        ed.getChoice().choose (1); pump (3);
        const bool menu = asked && cellOk (0, 49, 0) && cellOk (3, 49, 0xAB) && cellOk (5, 49, 0x2B);
        check (placed && undone, "ITEM 27: TRIPLETS 3 IN 4 - lines 0, 1 + M2B, 3 + MAB, 4; the EDx note left where it was; one undo step " + juce::String (placed ? "yes" : "NO (" + said + ")") + "; undone " + (undone ? "yes" : "NO"));
        check (twoLanes && blocked && same2 && tooFew && menu, "ITEM 27: refused with nothing changed - two lanes " + juce::String (twoLanes ? "yes" : "NO") + ", a note in the way " + (blocked && same2 ? "yes" : "NO")
               + ", past the block's end " + (tooFew ? "yes" : "NO") + "; the menu's TRIPLETS... > 3 IN 8: lines 0, 3 + MAB, 5 + M2B " + (menu ? "yes" : "NO"));
        put ({});
    }
    // (Production Workflow item 21) the keys K1-K10, owner-approved as proposed (23 Dec 2026): each does its action from the window; the keys
    // they sit beside keep theirs (Cmd+F FOLLOW, Cmd+2 the mixer's strips, Cmd+O / Cmd+S untouched by Shift) - the planted conflict controls
    static void keys21 (const juce::File& out)
    {
        line ("ITEM 21: THE KEYS K1-K10 (POLAR 1440 x 940)");
        using V = PaulaProcessor::EditorState::View;
        using K = juce::KeyPress; using MK = juce::ModifierKeys;
        Rig r (22);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song;
        const auto cmd = MK (MK::commandModifier), cmdShift = MK (MK::commandModifier | MK::shiftModifier);
        auto press = [&] (int code, MK m, juce::juce_wchar text = 0) { const bool used = ed.keyPressed (K (code, m, text)); settle(); return used; };
        ed.setView (V::Pattern); pump (3);
        const auto savedHook = prv::ui::menuHook();
        juce::String menuTitle;
        prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray&, std::function<void (int)>) { menuTitle = t; };
        // K1 NEW asks first
        press ('n', cmd);
        auto* alert = dynamic_cast<juce::AlertWindow*> (juce::Component::getCurrentlyModalComponent());
        const bool k1 = alert != nullptr && alert->getName() == "New song";
        if (alert != nullptr) { alert->exitModalState (0); pump (5); }
        // K2 LOOP on / off: with nothing marked it says so (as the button does); with lines 0-15 marked, on and off
        st.loopBlock = -1; st.loopOn = false; ed.refreshAll(); pump (2);
        press ('l', cmd); const bool refusedSaid = ! st.loopOn && ed.statusText.startsWith ("MARK A LOOP FIRST");
        st.loopBlock = st.block; st.loopFrom = 0; st.loopTo = 15; ed.refreshAll(); pump (2);
        press ('l', cmd); const bool loop1 = st.loopOn && ed.loopBtn.getToggleState() && ed.statusText == "LOOP ON (CMD+L)";
        press ('l', cmd); const bool k2 = refusedSaid && loop1 && ! st.loopOn && ! ed.loopBtn.getToggleState();
        st.loopBlock = -1; ed.refreshAll(); pump (2);
        // K3 CLONE IN PLACE: the position gets its own copy, one undo step
        st.seqPos = 1; ed.refreshAll(); pump (2);
        const int was = song.sequence[1]; const int u0 = pr.history.undoCount();
        press ('d', cmdShift);
        const bool k3 = song.sequence[1] != was && pr.history.undoCount() == u0 + 1;
        pr.history.undo(); ed.refreshAll(); pump (2);
        // K4 CHANGE INSTRUMENT... / K5 FILL... / K6 CONDITION... on highlighted notes
        ed.setView (V::Pattern); ed.pattern.selectRange (0, 15, 0, 0, 0, 4); pump (2);
        press ('i', cmd); const bool k4 = ed.getChoice().isVisible() && ed.getChoice().getTitle().startsWith ("CHANGE THE HIGHLIGHTED NOTES' INSTRUMENT");
        ed.getChoice().choose (-1); pump (3);
        menuTitle.clear(); press ('f', cmdShift); const bool k5 = menuTitle.startsWith ("FILL THE HIGHLIGHT");
        menuTitle.clear(); press ('j', cmd);
        const bool k6 = (ed.getChoice().isVisible() && ed.getChoice().getTitle().startsWith ("PLAY THE HIGHLIGHTED NOTES")) || menuTitle.startsWith ("PLAY THE HIGHLIGHTED NOTES");
        ed.getChoice().choose (-1); pump (3);
        // K7 SOLO the selected instrument; K8 MUTE / SOLO the cursor's track
        st.instrument = 0; st.track = 2; ed.refreshAll(); pump (2);
        press ('i', cmdShift); const bool solo1 = (pr.player.instSolo.load() & 1) != 0;
        press ('i', cmdShift); const bool k7 = solo1 && pr.player.instSolo.load() == 0;
        press ('m', cmdShift); const bool m1 = pr.muteSolo.trackMute[2];
        press ('m', cmdShift); const bool m2 = ! pr.muteSolo.trackMute[2];
        press ('o', cmdShift); const bool s1 = pr.muteSolo.trackSolo[2];
        press ('o', cmdShift); const bool k8 = m1 && m2 && s1 && ! pr.muteSolo.trackSolo[2];
        // K9 ARRANGER (again: back); K10 MODULATION
        const bool lane0 = st.showLane;
        press ('0', cmd); const bool lane1 = st.showLane && st.view == V::Pattern;
        press ('0', cmd); const bool k9 = lane1 != lane0 && st.showLane == lane0;
        press ('2', cmdShift, '@');
        const bool k10 = st.view == V::Mixer && ed.mixer.modPageView().isVisible();
        snapTo (ed, out, "item21_modulation_key_1440.png");
        // the planted conflict controls: the keys beside them keep theirs
        ed.setView (V::Pattern); pump (2);
        const bool f0 = st.follow; menuTitle.clear();
        press ('f', cmd); const bool followKept = st.follow != f0 && menuTitle.isEmpty();
        press ('f', cmd);
        press ('2', cmd); const bool mixerKept = st.view == V::Mixer && ! ed.mixer.modPageView().isVisible();
        ed.setView (V::Pattern); pump (2);
        prv::ui::menuHook() = savedHook;
        check (k1 && k2 && k3 && k4 && k5 && k6, "ITEM 21: K1 Cmd+N NEW asks first " + juce::String (k1 ? "yes" : "NO") + ", K2 Cmd+L LOOP on / off " + (k2 ? "yes" : "NO") + ", K3 Cmd+Shift+D CLONE IN PLACE (one undo step) "
               + (k3 ? "yes" : "NO") + ", K4 Cmd+I CHANGE INSTRUMENT... " + (k4 ? "yes" : "NO") + ", K5 Cmd+Shift+F FILL... " + (k5 ? "yes" : "NO") + ", K6 Cmd+J CONDITION... " + (k6 ? "yes" : "NO"));
        check (k7 && k8 && k9 && k10 && followKept && mixerKept, "ITEM 21: K7 Cmd+Shift+I SOLO instrument 01 (again: off) " + juce::String (k7 ? "yes" : "NO") + ", K8 Cmd+Shift+M / O MUTE / SOLO track 3 (again: off) "
               + (k8 ? "yes" : "NO") + ", K9 Cmd+0 ARRANGER (again: back) " + (k9 ? "yes" : "NO") + ", K10 Cmd+Shift+2 MODULATION " + (k10 ? "yes" : "NO") + "; kept: Cmd+F FOLLOW " + (followKept ? "yes" : "NO")
               + ", Cmd+2 the mixer's strips " + (mixerKept ? "yes" : "NO"));
    }
    // (Production Workflow item 45, PW12) BUGS & REQUESTS: the tab renamed; what was written before kept as it is; numbered entries across
    // kinds under one session line; images (a file, a drop, a capture) attached to the cursor's entry as files beside the notebook, shown and
    // enlarged, removed (the file kept in Removed); malformed, oversized and WebP files refused, nothing attached; thumbnails bounded; EXPORT
    // FEEDBACK ZIP read back - the text, the metadata and every image under its entry's name, byte for byte
    static void item45 (const juce::File& out)
    {
        line ("ITEM 45: BUGS & REQUESTS - NUMBERED ENTRIES, IMAGES, ZIP EXPORT (POLAR 1440 x 940)");
        Rig r (22);
        auto& ed = *r.ed; auto& np = ed.getNotes();
        const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ui2_item45");
        tmp.deleteRecursively(); tmp.createDirectory();
        prv::ui::NotesPanel::feedbackFileOverride() = tmp.getChildFile ("Feedback Notes.txt");
        const juce::String before = "[BUG]  20 Dec 2026 10:00  -  an old note\nthe fader jumped\n";
        prv::ui::NotesPanel::feedbackFileOverride().replaceWithText (before);
        auto png = [] (int w, int h, juce::Colour c)
        {
            juce::Image im (juce::Image::RGB, w, h, true); juce::Graphics g (im); g.fillAll (c); g.setColour (juce::Colours::white); g.drawLine (0, 0, (float) w, (float) h, 3.0f);
            juce::MemoryBlock mb; { juce::MemoryOutputStream mo (mb, false); juce::PNGImageFormat().writeImageToStream (im, mo); } return mb;
        };
        auto jpg = [] (int w, int h)
        {
            juce::Image im (juce::Image::RGB, w, h, true); juce::Graphics g (im); g.fillAll (juce::Colours::orange);
            juce::MemoryBlock mb; { juce::MemoryOutputStream mo (mb, false); juce::JPEGImageFormat().writeImageToStream (im, mo); } return mb;
        };
        const auto fA = tmp.getChildFile ("mixer shot.png"); { const auto d = png (320, 200, juce::Colours::darkblue); fA.replaceWithData (d.getData(), d.getSize()); }
        const auto fJ = tmp.getChildFile ("photo.jpg"); { const auto d = jpg (240, 160); fJ.replaceWithData (d.getData(), d.getSize()); }
        const auto fBad = tmp.getChildFile ("broken.png"); fBad.replaceWithText ("not an image at all");
        const auto fWebp = tmp.getChildFile ("shot.webp"); { juce::MemoryBlock w; w.append ("RIFF\x10\0\0\0WEBPVP8 ", 16); fWebp.replaceWithData (w.getData(), w.getSize()); }
        const auto fHuge = tmp.getChildFile ("huge.png");
        {
            auto d = png (8, 8, juce::Colours::red);   // (a PNG claiming 50000 x 50000 in its header: refused before anything is decoded)
            auto* b = static_cast<uint8_t*> (d.getData());
            for (int k : { 16, 20 }) { b[k] = 0; b[k + 1] = 0; b[k + 2] = 0xC3; b[k + 3] = 0x50; }
            fHuge.replaceWithData (d.getData(), d.getSize());
        }
        // 1. the tab, the old text, numbered entries, one session line
        ed.openNotes (true); pump (3);
        const bool tab = np.feedbackTabText() == "BUGS & REQUESTS" && np.showingFeedback() && np.box.getText().startsWith ("[BUG]  20 Dec 2026");
        np.addFeedbackEntry ("BUG"); np.box.insertTextAtCaret ("Mixer"); pump (2);
        np.addFeedbackEntry ("FEATURE"); np.box.insertTextAtCaret ("Bigger meters"); pump (2);
        np.addFeedbackEntry ("GUI"); np.box.insertTextAtCaret ("PARAMS"); pump (2);
        np.keep();
        const auto text1 = prv::ui::NotesPanel::feedbackFile().loadFileAsString().removeCharacters ("\r");
        const auto es = prv::ui::feedback::parse (text1);
        const bool numbered = es.size() == 3 && es[0].id() == "BUG_001" && es[0].title == "Mixer" && es[1].id() == "FEATURE_002" && es[1].title == "Bigger meters"
                              && es[2].id() == "GUI_003" && es[2].title == "PARAMS" && text1.startsWith (before.trimEnd())
                              && text1.indexOf ("=== SESSION ") == text1.lastIndexOf ("=== SESSION ") && text1.contains ("STEPS TO MAKE IT HAPPEN:") && text1.contains ("skin POLAR");
        check (tab && numbered, "ITEM 45: the tab BUGS & REQUESTS, the earlier text kept as it was " + juce::String (tab ? "yes" : "NO") + "; BUG 001 / FEATURE 002 / GUI 003 numbered across kinds under one session line (build, computer, skin, song), a BUG asking for steps, expected and actual "
               + (numbered ? "yes" : "NO (" + juce::String ((int) es.size()) + " entries)"));
        // 2. images: on BUG 001 (the cursor there) a PNG file and a dropped JPEG; a capture on GUI 003; refused: broken, WebP, too big
        np.box.setCaretPosition (np.box.getText().indexOf ("BUG 001") + 4); pump (2);
        const bool a1 = np.attachImageFile (fA);
        np.filesDropped ({ fJ.getFullPathName() }, 10, 10); pump (2);
        const auto bugImgs = np.currentImages();
        const auto saidBad = [&] (const juce::File& f, const juce::String& word) { const bool no = ! np.attachImageFile (f); return no && ed.statusText.contains ("NOT ATTACHED") && ed.statusText.contains (word); };
        const bool refused = saidBad (fBad, "NOT A PNG OR JPEG") && saidBad (fWebp, "WEBP") && saidBad (fHuge, "AT MOST");
        const bool unchangedByRefusals = np.currentImages() == bugImgs;
        np.box.setCaretPosition (np.box.getText().indexOf ("GUI 003") + 4); pump (2);
        const bool cap = np.capture(); pump (2);
        const auto guiImgs = np.currentImages();
        const auto folder = prv::ui::feedback::imagesFolder (prv::ui::NotesPanel::feedbackFile());
        const bool stored = a1 && bugImgs.size() == 2 && bugImgs[0] == "BUG_001_1.png" && bugImgs[1] == "BUG_001_2.jpg" && folder.getChildFile ("BUG_001_1.png").loadFileAsString().length() > 0
                            && cap && guiImgs.size() == 1 && guiImgs[0] == "GUI_003_1.png" && folder.getChildFile ("GUI_003_1.png").existsAsFile();
        // the capture is this window
        juce::Image capImg; { juce::FileInputStream in (folder.getChildFile ("GUI_003_1.png")); capImg = juce::PNGImageFormat().decodeImage (in); }
        const bool capSize = capImg.getWidth() == ed.getWidth() && capImg.getHeight() == ed.getHeight();
        check (stored && refused && unchangedByRefusals && capSize, "ITEM 45: images - a PNG file and a dropped JPEG on BUG 001 (BUG_001_1.png, BUG_001_2.jpg) and a CAPTURE of this window on GUI 003 (" + juce::String (capImg.getWidth()) + " x "
               + juce::String (capImg.getHeight()) + ") " + juce::String (stored && capSize ? "yes" : "NO") + "; a broken file, WebP and a 50000 x 50000 header refused and said, nothing attached " + (refused && unchangedByRefusals ? "yes" : "NO"));
        // 3. shown at the right, enlarged, removed (its file kept in Removed); thumbnails bounded
        np.box.setCaretPosition (np.box.getText().indexOf ("BUG 001") + 4); np.currentImages(); np.repaint(); pump (4);   // (the timer follows the cursor; asked at once here)
        snapTo (ed, out, "item45_bugs_requests_1440.png");
        const bool shown = np.rows.size() == 2 && np.rows[0].stored == "BUG_001_1.png";
        if (! shown) line ("     (rows " + juce::String ((int) np.rows.size()) + ", strip " + np.stripArea.toString() + ", images " + np.currentImages().joinIntoString (",") + ")");
        np.viewImage ("BUG_001_1.png"); pump (2);
        const bool enlarged = np.viewingImage();
        snapTo (ed, out, "item45_view_1440.png");
        np.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (2);
        const bool viewClosed = ! np.viewingImage() && np.isOpen();
        const bool removed = np.removeImage ("BUG_001_2.jpg") && np.currentImages() == juce::StringArray { "BUG_001_1.png" } && ! folder.getChildFile ("BUG_001_2.jpg").existsAsFile()
                             && folder.getChildFile ("Removed").getChildFile ("BUG_001_2.jpg").existsAsFile();
        for (int k = 0; k < 40; ++k) prv::ui::feedback::thumbnail (prv::ui::NotesPanel::feedbackFile(), "BUG_001_1.png", 40 + k);
        const bool bounded = prv::ui::feedback::thumbnailsCached() <= prv::ui::feedback::kThumbCache;
        check (shown && enlarged && viewClosed && removed && bounded, "ITEM 45: the cursor's entry's images at the right " + juce::String (shown ? "yes" : "NO") + ", VIEW enlarges and Esc closes it " + (enlarged && viewClosed ? "yes" : "NO")
               + ", REMOVE takes it out of the entry and keeps its file in Removed " + (removed ? "yes" : "NO") + ", thumbnails bounded (" + juce::String (prv::ui::feedback::thumbnailsCached()) + ") " + (bounded ? "yes" : "NO"));
        // 4. EXPORT FEEDBACK ZIP: read back - Feedback.txt (images named where the ZIP has them), the metadata, every image byte for byte
        const auto zip = np.exportZip (tmp);
        bool zipOk = false; juce::String zipSaid;
        if (zip.existsAsFile())
        {
            juce::ZipFile z (zip);
            auto read = [&] (const juce::String& n) { juce::MemoryBlock mb; const int i = z.getIndexOfFileName (n); std::unique_ptr<juce::InputStream> s (i >= 0 ? z.createStreamForEntry (i) : nullptr); if (s) s->readIntoMemoryBlock (mb); return mb; };
            const auto txt = read ("Feedback.txt").toString(), js = read ("Report_Metadata.json").toString();
            juce::MemoryBlock orig; folder.getChildFile ("BUG_001_1.png").loadFileAsData (orig);
            juce::MemoryBlock capOrig; folder.getChildFile ("GUI_003_1.png").loadFileAsData (capOrig);
            const auto meta = juce::JSON::parse (js);
            zipOk = z.getNumEntries() == 4 && txt.contains ("IMAGE: Images/BUG_001_Mixer.png (BUG_001_1.png)") && txt.contains ("[BUG]  20 Dec 2026") && read ("Images/BUG_001_Mixer.png") == orig
                    && read ("Images/GUI_003_PARAMS.png") == capOrig && meta["entries"].size() == 3 && meta["entries"][0]["id"].toString() == "BUG_001"
                    && meta["entries"][0]["images"][0]["file"].toString() == "Images/BUG_001_Mixer.png" && ed.statusText.startsWith ("EXPORTED AND CHECKED");
            zipSaid = juce::String (z.getNumEntries()) + " files";
        }
        check (zipOk, "ITEM 45: EXPORT FEEDBACK ZIP (" + zip.getFileName() + ", " + zipSaid + ") - Feedback.txt with each image named where it is, Report_Metadata.json (3 entries), Images/BUG_001_Mixer.png and GUI_003_PARAMS.png byte for byte; read back before it said so "
               + juce::String (zipOk ? "yes" : "NO"));
        np.close(); pump (2);
        prv::ui::NotesPanel::feedbackFileOverride() = juce::File();
        tmp.deleteRecursively();
    }
    // (MOD-V4 D) B's outstanding interface items: the mixer bars' modulation (the SENDS' and PAN's reach along the bar's foot, the marker,
    // the handle dragging the dock source's depth - the bar's value untouched, one undo step) and M-10 PREVIEW (stopped: the bank's sources
    // run privately so the markers move - the song's engine silent and the bank itself unchanged; playing: the song's engine again)
    static void modv4D (const juce::File& out)
    {
        line ("MOD-V4 D: THE MIXER BARS' MODULATION AND PREVIEW (POLAR 1440 x 940)");
        using V = PaulaProcessor::EditorState::View;
        Rig r (22);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& mx = ed.getMixer(); auto& dk = ed.bankDock;
        ed.setView (V::Mixer); mx.showStrips(); mx.refresh(); ed.resized(); pump (3);
        // 1. the bars: track 1's SEND A at 50% and its PAN centred, LFO 1 of the mixer's bank on both
        {
            auto* sa = mx.stripSendBar (0, 0); auto* pb = mx.stripPanBar (0);
            if (sa != nullptr) sa->setValue (0.5f, true);
            prv::ui::mapBankSource (pr, prv::kChanBank0, 0, prv::kModStripBase + 0, 1, 0.5f, "TRACK 1: SEND A");
            prv::ui::mapBankSource (pr, prv::kChanBank0, 0, prv::kModStripBase + 0, prv::kModStripPan, 0.4f, "TRACK 1: PAN");
            mx.tickStripsNow(); pump (3);
            const bool sendReach = sa != nullptr && std::abs (sa->modLo - 0.25f) < 0.01f && std::abs (sa->modHi - 0.75f) < 0.01f;
            const bool panReach = pb != nullptr && std::abs (pb->modLo - (pb->value - 0.2f)) < 0.01f && std::abs (pb->modHi - (pb->value + 0.2f)) < 0.01f;
            const bool noHandle = sa != nullptr && ! sa->modHandle;   // (the dock not showing the mixer bank)
            // the handle: the dock on the mixer's bank, LFO 4 picked; a press on SEND A's foot dragged right maps LFO 4 there and sets its depth
            prv::ui::dockShowHook() (prv::kChanBank0, true); ed.resized(); pump (3);
            dk.selectSource (3); mx.tickStripsNow(); pump (3);
            bool dragged = false; juce::String why;
            if (sa != nullptr)
            {
                const float v0 = sa->value; const int u0 = pr.history.undoCount();
                const auto foot = sa->modFootArea();
                const auto down = foot.getCentre();
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                const auto now = juce::Time::getCurrentTime();
                const bool shown = sa->modHandle;
                sa->mouseDown (juce::MouseEvent (src, down, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, sa, sa, now, down, now, 1, false));
                const juce::Point<float> right (down.x + (float) sa->getWidth() * 0.5f, down.y);
                sa->mouseDrag (juce::MouseEvent (src, right, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, sa, sa, now, down, now, 1, true));
                sa->mouseUp (juce::MouseEvent (src, right, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, sa, sa, now, down, now, 1, true));
                settle(); mx.tickStripsNow(); pump (3);
                float a = 0; bool on = false;
                for (const auto& o : prv::ui::bankRoutesOn (song, prv::kChanBank0, prv::kModStripBase + 0, 1)) if (o.source == 3) { a = o.amount; on = true; }
                dragged = shown && on && a > 0.15f && a < 0.35f && std::abs (sa->value - v0) < 1e-6f && pr.history.undoCount() == u0 + 1;
                why = "handle " + juce::String ((int) shown) + ", mapped " + juce::String ((int) on) + " " + juce::String (a, 3) + ", value " + juce::String (v0, 3) + " -> " + juce::String (sa->value, 3)
                      + ", undo steps " + juce::String (pr.history.undoCount() - u0);
            }
            snapTo (ed, out, "modv4_d_mixer_bars_1440.png");
            check (sendReach && panReach && noHandle && dragged, "MOD-V4 D: the bars' modulation - SEND A's reach 25% .. 75% " + juce::String (sendReach ? "yes" : "NO") + ", PAN's +/- 0.2 "
                   + (panReach ? "yes" : "NO") + "; no handle without the mixer's dock " + (noHandle ? "yes" : "NO") + "; the foot dragged: LFO 4 on SEND A, the value untouched, one undo step "
                   + (dragged ? "yes" : "NO (" + why + ")"));
        }
        // 2. PREVIEW: stopped, LFO 1 (on track 1's PAN) and ENV 1 (on its SEND B) - off: no marker moves; on: they move, the song's engine
        //    silent, the bank unchanged; playing: the song's engine's values again
        {
            auto& pv = prv::ui::BankPreview::get();
            prv::ui::mapBankSource (pr, prv::kChanBank0, prv::kBankEnv0, prv::kModStripBase + 0, 2, 0.5f, "TRACK 1: SEND B");
            dk.selectSource (0); pump (2);
            const auto bank0 = *prv::ui::bankOf (song, prv::kChanBank0);
            const auto reach = [&] (int t) { return prv::ui::bankReach (pr, prv::kModStripBase + t, prv::kModStripPan); };
            pv.setOn (false);
            const float off0 = reach (0).now;
            const bool previewKey = dk.previewBtn.isVisible() && ! dk.previewBtn.getToggleState();
            dk.previewBtn.triggerClick(); pump (2);
            const bool keyOn = pv.on() && dk.previewBtn.getToggleState();
            float lfoLo = 1e9f, lfoHi = -1e9f, envHi = 0.0f;
            for (int k = 0; k < 40; ++k)
            {
                pv.stepForTests (pr, prv::kChanBank0, 0.05);
                lfoLo = std::min (lfoLo, reach (0).now); lfoHi = std::max (lfoHi, reach (0).now); envHi = std::max (envHi, prv::ui::bankReach (pr, prv::kModStripBase + 0, 2).now);
            }
            const auto* eng = pr.player.mixer().bankMods.get();
            float engineOut = 0.0f;
            if (eng != nullptr) for (int k = 0; k < prv::kBankSources; ++k) engineOut = std::max (engineOut, std::abs (eng->uiOut[prv::modBankSlot (prv::kChanBank0, k)].load()));
            bool same = true;
            const auto& b1 = *prv::ui::bankOf (song, prv::kChanBank0);
            auto eqf = [] (float x, float y) { return std::memcmp (&x, &y, sizeof (float)) == 0; };   // (exactly: nothing saved may change)
            for (int k = 0; k < prv::kBankSources && same; ++k)
            {
                same = b1.src[k].source == bank0.src[k].source;
                for (int q = 0; q < prv::kModParams && same; ++q) same = eqf (b1.src[k].p[q], bank0.src[k].p[q]);
                for (int q = 0; q < prv::kModRoutes && same; ++q) same = b1.src[k].route[q].target == bank0.src[k].route[q].target && eqf (b1.src[k].route[q].amount, bank0.src[k].route[q].amount);
            }
            const bool moved = std::abs (off0) < 1e-9f && lfoHi - lfoLo > 0.05f && envHi > 0.05f;
            const bool silent = engineOut < 1e-9f;
            snapTo (ed, out, "modv4_d_preview_1440.png");
            pr.withLock ([&] { pr.player.playSong (0, 0); }); r.play (2);
            const bool playingOwn = ! pv.live (pr, prv::kChanBank0);
            pr.withLock ([&] { pr.player.stop(); }); r.play (1);
            dk.previewBtn.triggerClick(); pump (2);
            const bool offAgain = ! pv.on();
            check (previewKey && keyOn && moved && silent && same && playingOwn && offAgain,
                   "MOD-V4 D, M-10: PREVIEW (the dock's key " + juce::String (previewKey && keyOn ? "yes" : "NO") + ") - stopped, LFO 1's marker moves " + juce::String (lfoLo, 2) + " .. " + juce::String (lfoHi, 2)
                   + " and ENV 1's up to " + juce::String (envHi, 2) + " " + (moved ? "yes" : "NO") + "; the song's engine silent " + (silent ? "yes" : "NO (" + juce::String (engineOut, 3) + ")")
                   + "; the bank unchanged " + (same ? "yes" : "NO") + "; playing: the song's engine again " + (playingOwn ? "yes" : "NO") + "; off " + (offAgain ? "yes" : "NO"));
            prv::ui::dockShowHook() (prv::kChanBank0, false); ed.resized(); pump (2);
        }
    }
    // (MOD-V4 C, M-9) floating editors only: a plug-in loaded on the FX page opens its own window, never the page (no ATTACH / EXPAND); closed
    // by hand it stays closed (leaving and coming back doesn't reopen it); OPEN PLUG-IN WINDOW brings it back where it was; the plug-in itself
    // is never made again. The instrument plug-in page the same
    static void modv4Floating (const juce::File& out)
    {
        line ("MOD-V4 C: FLOATING PLUG-IN EDITORS ONLY (M-9) (POLAR 1440 x 940)");
        using V = PaulaProcessor::EditorState::View;
        Rig r (22, 1440, 940);
        r.ed->addToDesktop (juce::ComponentPeer::windowHasTitleBar); r.ed->setVisible (true); pump (60);
        prv_test::addTestPlugins (r.proc->pluginHost, { { "PRV FX A", false, 480, 220, false }, { "PRV SYNTH A", true, 560, 200, false } });
        auto& ed = *r.ed; auto& pr = *r.proc; auto& mx = ed.mixer;
        pr.editorState.instrument = 0; ed.refreshAll(); ed.resized(); pump (3);
        ed.instruments.fxOnlyBtn.onClick(); pump (5);
        const int made0 = prv_test::TestPluginCounters::instancesMade.load();
        chooseTestEffect (mx, "PRV FX A"); pump (10);
        auto* fx = pr.pluginAt (mx.effectSlot()) != nullptr ? &pr.pluginAt (mx.effectSlot())->instance() : nullptr;
        auto* w = pluginWindowFor (fx);
        const bool opened = fx != nullptr && w != nullptr && w->isShowing() && ! mx.editorEmbedded() && mx.detachBtn.getButtonText() == "PLUG-IN WINDOW: IN FRONT" && ! mx.expandBtn.isVisible();
        // its own size, never stretched, cropped or scaled: the window's content is the editor at the size it asked for (480 x 220), untransformed
        juce::String sizeSaid = "no window";
        const bool ownSize = [&]
        {
            auto* e = w != nullptr ? dynamic_cast<juce::AudioProcessorEditor*> (w->getContentComponent()) : nullptr;
            if (e == nullptr) return false;
            sizeSaid = juce::String (e->getWidth()) + " x " + juce::String (e->getHeight()) + (e->isTransformed() ? " (transformed)" : "");
            return e->getWidth() == 480 && e->getHeight() == 220 && ! e->isTransformed() && w->getContentComponent()->getLocalBounds() == juce::Rectangle<int> (480, 220);
        }();
        snapTo (ed, out, "modv4_floating_fx_page_1440.png");
        juce::Point<int> placed;
        // (the position read once the window manager has placed it - on X its frame lands after the move; NEW-043)
        if (w != nullptr) { w->setTopLeftPosition (w->getX() + 97, w->getY() + 71); settle(); pump (10); placed = w->getPosition(); w->closeButtonPressed(); pump (10); }
        const bool closed = pluginWindowFor (fx) == nullptr && ! mx.editorEmbedded() && mx.detachBtn.getButtonText() == "OPEN PLUG-IN WINDOW";
        ed.setView (V::Pattern); pump (3); ed.instruments.fxOnlyBtn.onClick(); pump (10);
        const bool stayed = pluginWindowFor (fx) == nullptr && ! mx.editorEmbedded();
        mx.detachBtn.triggerClick(); settle(); pump (10);   // (NEW-042: a click is a message - settled, then the window manager's placement)
        auto* w2 = pluginWindowFor (fx);
        // exact on the Mac and Windows; on X a window made again is offset by its window manager's frame when it maps (openbox: 1 x 20 px),
        // so Linux allows that frame and no more - a restore that failed opens over the app's middle, 97 x 71 px away (NEW-043)
       #if JUCE_LINUX
        const auto near = [&] (juce::Point<int> p) { return std::abs (p.x - placed.x) <= 8 && std::abs (p.y - placed.y) <= 32; };
       #else
        const auto near = [&] (juce::Point<int> p) { return p == placed; };
       #endif
        const bool back = w2 != nullptr && w2->isShowing() && near (w2->getPosition()) && ! mx.editorEmbedded();
        // (PW.5 native run 51600291308: the state went to a separate line, which the native step's log doesn't carry - now in the check's own line)
        juce::String whereSaid;
        if (! back)
        {
            const auto* dsp = w2 != nullptr ? juce::Desktop::getInstance().getDisplays().getDisplayForRect (w2->getScreenBounds()) : nullptr;
            whereSaid = " [reopened at " + (w2 != nullptr ? w2->getPosition().toString() + " (screen " + w2->getScreenBounds().toString() + ")" : juce::String ("no window")) + ", placed " + placed.toString()
                      + ", showing " + juce::String ((int) (w2 != nullptr && w2->isShowing())) + ", display area " + (dsp != nullptr ? dsp->userArea.toString() : juce::String ("-")) + "]";
            line ("     (" + whereSaid + ")");
        }
        const bool sameFx = prv_test::TestPluginCounters::instancesMade.load() == made0 + 1 && pr.pluginAt (mx.effectSlot()) != nullptr && &pr.pluginAt (mx.effectSlot())->instance() == fx;
        check (opened && ownSize, "M-9: a plug-in loaded on the FX page opens its own window, not the page; OPEN PLUG-IN WINDOW's key says it's in front; no EXPAND " + juce::String (opened ? "yes" : "NO")
               + "; at its own size, unscaled (" + sizeSaid + ") " + (ownSize ? "yes" : "NO"));
        // its parameters in the page: listed, searched, LEARNed from a control moved in its window, mapped by ID from the right-click
        {
            auto& pl = mx.pluginParamList();
            pl.refresh(); pump (3);
            const bool listed = pl.isVisible() && pl.shownNames().contains ("GAIN") && pl.shownNames().contains ("TONE");
            pl.setSearch ("TO"); pump (2);
            const bool searched = pl.shownNames().size() == 1 && pl.shownNames()[0] == "TONE";
            pl.setSearch (""); pl.setLearn (true); pl.tickLearn();
            if (fx != nullptr) fx->getParameters()[1]->setValueNotifyingHost (0.9f);   // (as a control turned in its window)
            pl.tickLearn();
            const juce::String learnSaid = ed.statusText;
            pump (2);
            const bool learned = pl.selectedParameter() == 1 && learnSaid.contains ("LEARNED: TONE");
            pl.setLearn (false);
            const juce::StringArray savedAsked = {};
            juce::StringArray asked2; std::function<void (int)> answer2;
            const auto savedHook = prv::ui::menuHook();
            prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked2 = names; answer2 = f; };
            auto items = pl.rowMenuItems (1);
            bool mapped = false;
            for (auto& it : items) if (it.name.startsWith ("MAP MODULATION... (INSTRUMENT 01")) { it.action(); settle(); break; }
            for (int i = 0; i < asked2.size(); ++i) if (asked2[i].startsWith ("LFO 1")) { answer2 (i); settle(); break; }
            prv::ui::menuHook() = savedHook;
            if (auto* b = pr.song.instruments[0].bank.get()) for (const auto& rt : b->src[0].route) if (rt.valid() && rt.target == mx.effectSlot() && rt.param == 1 && rt.paramId == "tone") mapped = true;
            const bool automate = [&] { for (const auto& it : items) if (it.name.startsWith ("AUTOMATE")) return true; return false; }();
            snapTo (ed, out, "modv4_plugin_params_1440.png");
            check (listed && searched && learned && mapped && automate, "MOD-V4 C: the plug-in's parameters in the page " + juce::String (listed ? "yes" : "NO") + ", searched (TO: TONE alone) "
                   + (searched ? "yes" : "NO") + ", LEARNed from a control moved in its window " + (learned ? "yes" : "NO (picked " + juce::String (pl.selectedParameter()) + ", said: " + learnSaid + ")") + ", right-click MAP MODULATION (LFO 1, by its ID \"tone\") "
                   + (mapped ? "yes" : "NO") + " and AUTOMATE offered " + (automate ? "yes" : "NO"));
        }
        check (closed && stayed && back && sameFx, "M-9: closed by hand it stays closed (nothing in the page; leaving and coming back doesn't reopen it) " + juce::String (closed && stayed ? "yes" : "NO")
               + "; OPEN brings it back where it was " + (back ? "yes" : "NO" + whereSaid) + "; the plug-in never made again " + (sameFx ? "yes" : "NO"));
        if (auto* w3 = pluginWindowFor (fx)) { w3->closeButtonPressed(); pump (5); }
        // a plug-in instrument: its window floats, its parameters are in the instrument page; AUTOMATE opens its lane by the parameter
        {
            pr.editorState.instrument = 2; ed.refreshAll(); ed.setView (V::Synth); pump (4);
            const bool chosen = chooseTestInstrument (ed.synthPage, "PRV SYNTH A"); pump (10);
            ed.synthPage.refresh(); pump (3);
            auto& pl = ed.synthPage.pluginParamList();
            pl.refresh(); pump (2);
            auto* syn = pr.hostedInstanceFor (prv::kAutoInstrumentBase + 2);
            const bool floats = syn != nullptr && pluginWindowFor (syn) != nullptr && ! ed.synthPage.editorEmbedded();
            const bool listed = pl.isVisible() && ! pl.getBounds().isEmpty() && pl.target() == prv::kAutoInstrumentBase + 2 && pl.shownNames().contains ("TONE");
            snapTo (ed, out, "modv4_instrument_params_1440.png");
            auto items = pl.rowMenuItems (1);
            for (auto& it : items) if (it.name.startsWith ("AUTOMATE")) { it.action(); settle(); break; }
            const bool automated = pr.editorState.showAutomation && ed.statusText.startsWith ("AUTOMATION: ") && ed.statusText.contains ("TONE");
            const bool mapOffered = [&] { for (const auto& it : items) if (it.name.startsWith ("MAP MODULATION")) return true; return false; }();
            check (chosen && floats && listed && mapOffered && automated, "MOD-V4 C: a plug-in instrument floats in its own window " + juce::String (floats ? "yes" : "NO") + "; its parameters in the instrument page "
                   + (listed ? "yes" : "NO") + "; right-click: MAP MODULATION " + (mapOffered ? "yes" : "NO") + ", AUTOMATE opens its lane (" + ed.statusText.substring (0, 60) + ") " + (automated ? "yes" : "NO"));
            // its lane knows the parameter by its ID: drawn (recorded) on TONE it carries "tone"; renumbered, found again; an ID the plug-in hasn't
            // got: kept, not played, listed with what is missing
            {
                const int tgt = prv::kAutoInstrumentBase + 2;
                pr.player.uiEnvBlock.store (0); pr.player.uiEnvPos.store (2.0f);   // (as if playing block 000, line 2)
                const bool recorded = ed.getAutomation().recordPoint (tgt, 1, 0.7f, "INSTRUMENT 03: TONE");
                ed.getAutomation().endRecordPass();
                pr.player.uiEnvBlock.store (-1); pr.player.uiEnvPos.store (-1.0f);
                prv::AutoLane* ln = nullptr;
                for (auto& l : pr.song.blocks[0].lanes) if (l.target == tgt) ln = &l;
                const bool idKept = recorded && ln != nullptr && ln->paramId == "tone" && ln->param == 1;
                if (ln != nullptr) pr.withLock ([&] { ln->param = 0; });   // (as if the plug-in had renumbered its parameters)
                pr.resolveHostedRoutes();
                const bool refound = ln != nullptr && ln->param == 1 && ! ln->missing;
                if (ln != nullptr) pr.withLock ([&] { ln->paramId = "no-such-parameter"; });
                const auto gone = pr.resolveHostedRoutes();
                const bool missing = ln != nullptr && ln->missing && ln->points.size() == 1 && gone.size() == 1 && gone[0].contains ("LANE") && gone[0].contains ("NO PARAMETER no-such-parameter");
                if (ln != nullptr) pr.withLock ([&] { ln->paramId = "tone"; });
                pr.resolveHostedRoutes();
                const bool backOn = ln != nullptr && ! ln->missing && ln->param == 1;
                check (idKept && refound && missing && backOn, "MOD-V4 C: a lane on a plug-in parameter carries its ID (\"tone\") " + juce::String (idKept ? "yes" : "NO") + "; renumbered, found again by it "
                       + (refound ? "yes" : "NO") + "; an ID the plug-in hasn't got: kept, not played, said " + (missing ? "yes" : "NO") + "; the ID back: played again " + (backOn ? "yes" : "NO"));
            }
            // (PW.5: the native check found MAP MODULATION on a plug-in instrument's parameter moving nothing) LFO 1 on its TONE: the route keeps
            // the value TONE had when mapped; playing, TONE swings round it; unmapped (undone), TONE back to that value
            {
                pr.withLock ([&] { for (auto& b : pr.song.blocks) b.lanes.clear(); });
                auto* tone = syn != nullptr && syn->getParameters().size() > 1 ? syn->getParameters()[1] : nullptr;
                if (tone != nullptr) tone->setValueNotifyingHost (0.3f);
                const auto saved2 = prv::ui::menuHook();
                juce::StringArray asked3; std::function<void (int)> answer3;
                prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked3 = names; answer3 = f; };
                for (auto& it : pl.rowMenuItems (1)) if (it.name.startsWith ("MAP MODULATION")) { it.action(); settle(); break; }
                for (int i = 0; i < asked3.size(); ++i) if (asked3[i].startsWith ("LFO 1")) { if (answer3) answer3 (i); settle(); break; }
                prv::ui::menuHook() = saved2;
                float base3 = -1.0f;
                if (auto* b = pr.song.instruments[2].bank.get()) for (auto& q : b->src[0].route) if (q.valid() && q.target == prv::kAutoInstrumentBase + 2 && q.paramId == "tone") base3 = q.base;
                float lo = 2.0f, hi = -1.0f;
                pr.withLock ([&] { pr.player.playSong (0, 0); });
                for (int b = 0; b < 200; ++b) { r.play (1); const float x = tone != nullptr ? tone->getValue() : 0.0f; lo = std::min (lo, x); hi = std::max (hi, x); }
                pr.withLock ([&] { pr.player.stop(); });
                const bool picked = std::abs (base3 - 0.3f) < 1e-3f;
                const bool moves = hi - lo > 0.1f && lo < 0.3f && hi > 0.3f;
                pr.history.undo(); ed.refreshAll(); pump (2);
                pr.withLock ([&] { pr.player.playSong (0, 0); }); r.play (4); pr.withLock ([&] { pr.player.stop(); });
                const bool back = tone != nullptr && std::abs (tone->getValue() - 0.3f) < 0.01f;
                check (picked && moves && back, "MOD-V4 C: LFO 1 mapped on the plug-in instrument's TONE keeps its value when mapped (0.300: " + juce::String (base3, 3) + ") " + juce::String (picked ? "yes" : "NO")
                       + "; playing, TONE swings round it (" + juce::String (lo, 3) + " - " + juce::String (hi, 3) + ") " + (moves ? "yes" : "NO") + "; unmapped, back to 0.300 ("
                       + (tone != nullptr ? juce::String (tone->getValue(), 3) : juce::String ("-")) + ") " + (back ? "yes" : "NO"));
            }
            if (auto* w4 = pluginWindowFor (syn)) { w4->closeButtonPressed(); pump (5); }
        }
    }
    // (M-5, owner 24 Dec 2026) the V4 interface as POLAR's default: the same pages before (the earlier layout) and after - the GUI-change
    // screenshots - with the effect page's dial sizes printed for D1
    static void m5Shots (const juce::File& out)
    {
        line ("M-5. THE V4 INTERFACE AS POLAR'S DEFAULT: BEFORE (THE EARLIER LAYOUT) AND AFTER - EDIT, FX, EQ / FX, THE MIXER, SONG MODULATORS");
        using V = PaulaProcessor::EditorState::View;
        bool asDesigned = true;
        juce::String said;
        for (auto size : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 2056, 1224 } })
            for (bool v4 : { false, true })
            {
                const juce::ScopedValueSetter<bool> layout (prv::ui::modV4Default(), v4);
                Rig r (22, size.x, size.y);
                auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& mx = ed.getMixer(); auto& st = pr.editorState;
                const juce::String tag = juce::String (v4 ? "after_" : "before_"), sz = juce::String (size.x) + "x" + juce::String (size.y);
                auto shot = [&] (const char* name) { ed.resized(); pump (5); snapTo (ed, out, "m5_" + tag + name + "_" + sz + ".png"); };
                pr.withLock ([&] {
                    prv::makeBuiltin (song.instruments[1], prv::kSubKey);
                    prv::initFxSlot (song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::Vast);
                    prv::initFxSlot (song.mixer.slot (prv::instrumentSlot (0, 1)), prv::FxType::Dimension);
                    prv::initModulator (song.mixer.mods.mod[0], prv::ModSource::Lfo);
                    song.mixer.mods.mod[0].route[0] = { prv::instrumentSlot (0, 0), 1, 0.5f, 0.5f, "INSTRUMENT 01 VAST" };
                });
                pr.updateMixerEffects();
                auto dockFor = [&] (int bank) { return ed.bankDock.isVisible() && ed.bankDock.bank() == bank; };
                st.instrument = 1; ed.refreshAll(); ed.setView (V::Engine); pump (5); shot ("edit_sub");
                const bool onEdit = dockFor (1) && ! ed.sequence.isVisible();
                juce::String dials;
                for (int ins : { 0, 1 })
                {
                    st.instrument = 0; ed.setView (V::Pattern); ed.refreshAll(); pump (2);
                    ed.getInstruments().fxOnlyBtn.onClick(); pump (3);
                    mx.openEffect (prv::instrumentSlot (0, ins)); pump (3);
                    shot (ins == 0 ? "fx_page_vast" : "fx_page_dimension");
                    if (ins == 0) asDesigned = asDesigned && (dockFor (0) == v4);
                    dials << (ins == 0 ? "VAST " : "DIMENSION ") << juce::String (mx.fxDialNow, 1) << " units (page " << mx.getBounds().toString() << ")  ";
                }
                st.instrument = 0; ed.refreshAll(); ed.getInstruments().openEqFx(); pump (5); shot ("eq_fx_page");
                ed.setView (V::Mixer); mx.showStrips(); mx.refresh(); pump (3); shot ("mixer");
                const bool mixerClear = ! ed.bankDock.isVisible();
                mx.showMods (0); mx.refresh(); pump (3); shot ("song_modulators");
                line ("     " + tag + sz + ": the FX page's dials - " + dials);
                const bool ok = (onEdit == v4) && mixerClear;
                if (! ok) said << " [" << tag << sz << ": EDIT dock " << (int) onEdit << ", mixer clear " << (int) mixerClear << "]";
                asDesigned = asDesigned && ok;
            }
        check (asDesigned, "M-5: before - no dock unless asked for; after - the dock fixed on EDIT and FX, the panels hidden; the normal mixer clear in both (m5_before_* / m5_after_* shots)" + said);
    }
    // (PW.6) the unified modulation interface as built, for the review against the approved design: every page that has the dock, the mixer
    // with and without it, the matrix - at the owner's size and two smaller ones
    static void pw6Shots (const juce::File& out)
    {
        line ("PW.6. THE UNIFIED MODULATION INTERFACE (POLAR): SCREENSHOTS");
        using V = PaulaProcessor::EditorState::View;
        for (auto size : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 1280, 800 }, juce::Point<int> { 1024, 700 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& pr = *r.proc; auto& song = pr.song; auto& mx = ed.getMixer(); auto& st = pr.editorState; auto& dk = ed.bankDock;
            const juce::String sz = "_" + juce::String (size.x) + ".png";
            auto shot = [&] (const char* name) { ed.resized(); pump (5); ed.timerCallback(); pump (2); snapTo (ed, out, "pw6_" + juce::String (name) + sz); };
            pr.withLock ([&] {
                prv::makeBuiltin (song.instruments[1], prv::kSubKey);
                prv::initFxSlot (song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::Drive);
                prv::initFxSlot (song.mixer.slot (prv::instrumentSlot (1, 0)), prv::FxType::Phaser);
                prv::initFxSlot (song.mixer.slot (prv::trackSlot (0, 0)), prv::FxType::Filter);
                prv::initFxSlot (song.mixer.slot (prv::returnSlot (0, 0)), prv::FxType::DubDelay);
                prv::initFxSlot (song.mixer.slot (prv::masterSlot (0)), prv::FxType::Compressor);
                prv::initFxSlot (song.mixer.slot (prv::groupSlot (0, 0)), prv::FxType::Chorus);
                prv::initModulator (song.mixer.mods.mod[0], prv::ModSource::Lfo);
                song.mixer.mods.mod[0].route[0] = { prv::instrumentSlot (0, 0), 0, 0.5f, 0.5f, "INSTRUMENT 01 DRIVE: DRIVE" };
            });
            pr.updateMixerEffects();
            const auto& ps = prv::builtinParams (prv::kSubKey);
            std::vector<int> c; for (int i = 0; i < (int) ps.size() && (int) c.size() < 6; ++i) if (ps[(size_t) i].kind != 3) c.push_back (i);
            auto name = [&] (int p) { return "SUB: " + juce::String (ps[(size_t) p].name); };
            const int ins = prv::kAutoInstrumentBase + 1;
            prv::ui::mapBankSource (pr, 1, 0, ins, c[0], 0.42f, name (c[0]));
            prv::ui::mapBankSource (pr, 1, prv::kBankDraw0 + 1, ins, c[1], -0.35f, name (c[1]));
            prv::ui::mapBankSource (pr, 1, prv::kBankEnv0, ins, c[2], 0.3f, name (c[2]));
            prv::ui::mapBankSource (pr, 1, 0, ins, c[3], -0.25f, name (c[3]));
            prv::ui::mapBankSource (pr, 1, 0, prv::instrumentSlot (1, 0), 0, 0.3f, "INSTRUMENT 02 PHASER: RATE");
            prv::ui::mapBankSource (pr, prv::kChanBank0, 0, prv::kModStripBase + 0, 0, 0.3f, "TRACK 1: VOLUME");
            prv::ui::mapBankSource (pr, prv::kChanBank0, 1, prv::kModStripBase + 0, prv::kModStripPan, 0.4f, "TRACK 1: PAN");
            prv::ui::mapBankSource (pr, prv::kChanBank0, 0, prv::trackSlot (0, 0), 1, 0.35f, "TRACK 1 FILTER: CUTOFF");
            st.instrument = 1; ed.refreshAll();
            ed.setView (V::Pattern); shot ("pattern");
            ed.goNav (prv::ui::PolarNav::Builtin); dk.selectSource (0); shot ("builtin_edit_lfo");
            dk.selectSource (prv::kBankDraw0 + 1); shot ("builtin_edit_draw");
            dk.selectSource (prv::kBankEnv0); shot ("builtin_edit_env");
            ed.goNav (prv::ui::PolarNav::Params); dk.selectSource (0); shot ("params");
            ed.goNav (prv::ui::PolarNav::InstrFx); shot ("instr_fx");
            ed.goNav (prv::ui::PolarNav::TrackFx); shot ("track_fx");
            ed.goNav (prv::ui::PolarNav::GroupFx); shot ("group_fx");
            ed.goNav (prv::ui::PolarNav::SendAFx); shot ("send_a_fx");
            ed.goNav (prv::ui::PolarNav::MasterFx); shot ("master_fx");
            ed.goNav (prv::ui::PolarNav::Groups); shot ("groups");
            mx.showGroupsView (false);
            ed.setView (V::Mixer); mx.showStrips(); shot ("mixer");
            prv::ui::dockShowHook() (prv::kChanBank0, true); shot ("mixer_dock");
            ed.openMatrix(); shot ("matrix");
        }
    }
    static void c07to10 (const juce::File& out)
    {
        line ("PW.4 C07-C10: CMD-CLICK CLONING, FX ENTRY, FX SHIFT SELECTION, SELECT ALL MATCHING FX COMMANDS (POLAR 1440 x 940)");
        using K = juce::KeyPress;
        Rig r (22);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song; auto& sq = ed.sequence; auto& pe = ed.pattern;
        // C07: positions 000, 002 and 004 picked one by one (Cmd-click), 001 and 003 not; CLONE IN PLACE: each picked its own copy
        {
            pr.withLock ([&] { song.sequence = { 0, 1, 0, 2, 0 }; });
            st.seqPos = 0; ed.refreshAll(); pump (3);
            const auto seq0 = song.sequence; const int u0 = pr.history.undoCount();
            sq.seqOps().select (0, 0);
            sq.pickPosition (2); sq.pickPosition (4); sq.pickPosition (3); sq.pickPosition (3);   // (003 in, then out again)
            ed.refreshAll(); pump (2);
            const bool picked = st.seqPicked == std::vector<int> { 0, 2, 4 } && ed.statusText.contains ("PICKED");
            const auto lines = prv::ui::SeqEditor::sharedMenuLines() (2);
            const bool menuSays = ! lines.empty() && lines.front().name == "CLONE IN PLACE (EACH PICKED POSITION ITS OWN COPY)";
            snapTo (ed, out, "pw5_c07_picked_1440.png");
            sq.cloneInPlaceBtn.triggerClick(); settle(); ed.refreshAll(); pump (2);
            const auto& s = song.sequence;
            const bool own = s.size() == 5 && s[1] == 1 && s[3] == 2 && s[0] != 0 && s[2] != 0 && s[4] != 0 && s[0] != s[2] && s[2] != s[4] && s[0] != s[4]
                             && pr.history.undoCount() == u0 + 1 && ed.statusText.startsWith ("POSITIONS 000, 002, 004 NOW PLAY THEIR OWN COPIES");
            pr.history.undo(); ed.refreshAll(); pump (2);
            const bool undone = song.sequence == seq0;
            sq.seqOps().select (1, 1);   // (a plain pick: a range again)
            const bool back = st.seqPicked.empty();
            check (picked && menuSays && own && undone && back, "C07: Cmd-click picks 000, 002, 004 (003 in and out again) " + juce::String (picked ? "yes" : "NO") + "; the menu line says PICKED "
                   + (menuSays ? "yes" : "NO") + "; CLONE IN PLACE: each its own copy, 001 / 003 untouched, one undo step " + (own ? "yes" : "NO") + "; undone " + (undone ? "yes" : "NO")
                   + "; a plain click is a range again " + (back ? "yes" : "NO"));
        }
        // C08: C, 4, 0 typed in FX1 (and FX2): the cursor along the command, then back to its first column and the edit step
        {
            ed.setView (PaulaProcessor::EditorState::View::Pattern); st.showFx2 = true; ed.refreshAll(); ed.resized(); pump (2);
            st.editMode = true; st.block = song.sequence[0]; st.line = 4; st.track = 2; st.step = 1; st.follow = false;
            const int blk = song.safeBlock (st.block);
            pr.withLock ([&] { auto& c = song.blocks[(size_t) blk].at (4, 2); c = prv::Cell {}; c.note = 25; c.instr = 1; song.blocks[(size_t) blk].at (5, 2) = prv::Cell {}; });
            juce::String trail;
            auto type = [&] (int col, const char* keys)
            {
                st.column = col; st.line = 4; trail.clear();
                for (const char* k = keys; *k; ++k) { pe.keyPressed (K (*k, 0, (juce::juce_wchar) *k)); trail << st.column << "/" << st.line << " "; }
            };
            type (3, "c40");
            const auto& c = song.blocks[(size_t) blk].at (4, 2);
            const bool fx1 = c.cmd == 0x0C && c.param == 0x40 && c.note == 25 && c.instr == 1 && trail.trim() == "4/4 5/4 3/5";
            const juce::String t1 = trail;
            type (6, "a12");
            const bool fx2 = c.cmd2 == 0x0A && c.param2 == 0x12 && c.cmd == 0x0C && trail.trim() == "7/4 8/4 6/5";
            check (fx1 && fx2, "C08: C40 typed in FX1 - the cursor C -> 4 -> 0, then FX1's first column on the next line (" + t1.trim() + ") " + juce::String (fx1 ? "yes" : "NO")
                   + "; A12 in FX2 the same (" + trail.trim() + ") " + (fx2 ? "yes" : "NO") + "; the note and instrument untouched");
        }
        // C09: Shift+Down in FX1 marks FX1 alone, past the rows shown; Delete clears FX1's entries only
        {
            const int blk = song.safeBlock (st.block);
            const int lines = song.blocks[(size_t) blk].lines;
            pr.withLock ([&] { for (int l = 0; l < lines; ++l) { auto& c = song.blocks[(size_t) blk].at (l, 2); c = prv::Cell {}; c.note = 25; c.instr = 1; c.cmd = 0x0C; c.param = (uint8_t) l; c.cmd2 = 0x08; c.param2 = 0x80; } });
            pe.clearSelection(); st.column = 4; st.line = 0;
            const int rows = std::max (1, (int) ((float) pe.getHeight() / std::max (1.0f, pe.rowHeightForTest())));   // (about the rows shown)
            for (int i = 0; i < rows + 5 && i < lines - 1; ++i) pe.keyPressed (K (K::downKey, juce::ModifierKeys::shiftModifier, 0));
            int a = 0, b = 0, t0 = 0, t1 = 0, bk = 0;
            const bool area = pe.selectionArea (bk, a, b, t0, t1) && a == 0 && b == std::min (rows + 5, lines - 1) && t0 == 2 && t1 == 2 && ! pe.instrumentSelection();
            const int u = pr.history.undoCount();
            pe.keyPressed (K (K::deleteKey, 0, 0));
            bool onlyFx1 = true;
            for (int l = 0; l < lines; ++l)
            {
                const auto& c = song.blocks[(size_t) blk].at (l, 2);
                const bool inside = l <= b;
                onlyFx1 = onlyFx1 && c.note == 25 && c.instr == 1 && c.cmd2 == 0x08 && c.param2 == 0x80 && (inside ? (c.cmd == 0 && c.param == 0) : (c.cmd == 0x0C && c.param == (uint8_t) l));
            }
            const bool oneStep = pr.history.undoCount() == u + 1;
            pr.history.undo();
            check (area && onlyFx1 && oneStep, "C09: Shift+Down x " + juce::String (rows + 5) + " in FX1 (" + juce::String (rows) + " rows shown) marks FX1 of track 3 alone, lines 0-" + juce::String (b) + " "
                   + juce::String (area ? "yes" : "NO") + "; Delete clears those FX1 entries only - notes, instruments, FX2 and the lines below kept " + (onlyFx1 ? "yes" : "NO") + "; one undo step " + (oneStep ? "yes" : "NO"));
        }
        // C10: SELECT ALL MATCHING FX COMMANDS - every Cxx in FX1 of the track (any value), the 9xx between not; Delete and FILL FADE touch only those
        {
            const int blk = song.safeBlock (st.block);
            const int lines = song.blocks[(size_t) blk].lines;
            pr.withLock ([&]
            {
                for (int l = 0; l < lines; ++l) song.blocks[(size_t) blk].at (l, 2) = prv::Cell {};
                for (int l = 0; l < lines; l += 4) { auto& c = song.blocks[(size_t) blk].at (l, 2); c.note = 25; c.instr = 1; c.cmd = 0x0C; c.param = (uint8_t) (0x10 + l); }
                for (int l = 2; l < lines; l += 4) { auto& c = song.blocks[(size_t) blk].at (l, 2); c.cmd = 0x09; c.param = 0x33; }
            });
            pe.clearSelection(); st.column = 3; st.line = 8;
            const int n = pe.selectMatchingCommands();
            bool marks = n == (lines + 3) / 4 && pe.partialSelection();
            for (int l = 0; l < lines; ++l) marks = marks && pe.lineSelected (l) == (l % 4 == 0);
            snapTo (ed, out, "pw5_c10_matching_1440.png");
            // FILL FADE (every line) on the highlight: the Cxx alone take C10 .. Cxx in proportion; the 9xx between kept
            const int u = pr.history.undoCount();
            const int wrote = pe.fillCommand (0, false, false);
            bool fadeOk = wrote > 0 && pr.history.undoCount() == u + 1;
            for (int l = 0; l < lines; ++l)
            {
                const auto& c = song.blocks[(size_t) blk].at (l, 2);
                if (l % 4 == 2) fadeOk = fadeOk && c.cmd == 0x09 && c.param == 0x33;
                else if (l % 4 != 0) fadeOk = fadeOk && c.cmd == 0 && c.param == 0;
            }
            pr.history.undo();
            n == 0 ? (void) 0 : (void) pe.selectMatchingCommands();
            pe.keyPressed (K (K::deleteKey, 0, 0));
            bool delOk = true;
            for (int l = 0; l < lines; ++l)
            {
                const auto& c = song.blocks[(size_t) blk].at (l, 2);
                if (l % 4 == 0) delOk = delOk && c.cmd == 0 && c.note == 25;
                else if (l % 4 == 2) delOk = delOk && c.cmd == 0x09 && c.param == 0x33;
            }
            pr.history.undo();
            // the command window offers it on a cell with a command, not on an empty one
            pe.openCommandMenu (8, 2, 1); pump (2);
            auto* pk = pe.commandMenu();
            const bool offered = pk != nullptr && pk->onSelectMatching != nullptr;
            pe.closeCommandMenu();
            pe.openCommandMenu (1, 2, 1); pump (2);
            const bool notOnEmpty = pk != nullptr && pk->onSelectMatching == nullptr;
            pe.closeCommandMenu();
            check (marks && fadeOk && delOk && offered && notOnEmpty, "C10: SELECT ALL MATCHING on C18 marks the " + juce::String (n) + " Cxx in FX1 of track 3 alone, the 9xx between not "
                   + juce::String (marks ? "yes" : "NO") + "; FILL FADE writes only those (" + juce::String (wrote) + "), one undo step " + (fadeOk ? "yes" : "NO") + "; Delete clears only those "
                   + (delOk ? "yes" : "NO") + "; the command window offers it on a command " + (offered ? "yes" : "NO") + ", not on an empty cell " + (notOnEmpty ? "yes" : "NO"));
        }
    }
    // ---- PW.4 C06 (the owner's failed test 14): a sample, a built-in synth or a VST3 / AU loaded into an instrument that has a sound asks
    // KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL; an empty one loads at once; a file that can't be read touches nothing
    static void c06LoadAsk()
    {
        line ("PW.4 C06: LOADING INTO AN INSTRUMENT THAT HAS A SOUND - KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL (POLAR 1440 x 940)");
        Rig r (22);
        auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& pr = *r.proc;
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_c06");
        dir.deleteRecursively(); dir.createDirectory();
        const auto wav = dir.getChildFile ("C06_NEW.wav");
        {
            juce::WavAudioFormat fmt;
            std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (wav), 44100.0, 1, 16, {}, 0));
            juce::AudioBuffer<float> b (1, 12345);
            for (int i = 0; i < 12345; ++i) b.setSample (0, i, 0.4f * (float) std::sin (0.05 * i));
            if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, 12345);
        }
        dir.getChildFile ("C06_BROKEN.wav").replaceWithText ("not a sound");
        auto& br = ed.browser;
        auto row = [&] (const juce::String& n) { br.setDirectory (dir); pump (2); for (int i = 0; i < (int) br.entries.size(); ++i) if (br.entries[(size_t) i].file.getFileName() == n) return i; return -1; };
        auto setUp = [&] (int i)
        {
            pr.withLock ([&]
            {
                auto& a = song.instruments[(size_t) i];
                a.volume = 20; a.outDb = -6.0f; a.eq.band[0] = { true, true, prv::EqType::Bell, 300.0f, -4.0f, 1.0f };
                prv::initFxSlot (song.mixer.inst[i][0], prv::FxType::Drive);
            });
            pr.updateMixerEffects();
        };
        const bool occupied = song.instruments[0].hasData() && ! song.instruments[0].isPlugin();
        setUp (0);
        const auto before = song.instruments[0];
        auto same = [&] (const prv::Instrument& a) { return a.data == before.data && a.name == before.name && a.volume == before.volume && std::abs (a.outDb - before.outDb) < 1e-6f && a.eq.band[0].used && song.mixer.inst[0][0].type == prv::FxType::Drive; };
        st.instrument = 0; ed.refreshAll();
        // asked, nothing changed while asking; CANCEL: as it was, no undo step
        int u = pr.history.undoCount();
        br.selected = row ("C06_NEW.wav"); br.loadSelected(); pump (2);
        auto& c = ed.getChoice();
        const bool asked = c.isVisible() && c.getTitle().contains ("INTO IT?") && c.numAnswers() == 3 && c.answerText (0).startsWith ("KEEP SETTINGS & LOAD")
                           && c.answerText (1).startsWith ("CLEAR SETTINGS & LOAD") && c.answerText (2).startsWith ("CANCEL") && same (song.instruments[0]);
        answerLoad (ed, 2);
        const bool cancelled = same (song.instruments[0]) && pr.history.undoCount() == u && ed.statusText.contains ("NOTHING LOADED");
        // KEEP: the new sample, VOL / OUT / EQ / the insert kept, one undo step; undone: as it was
        br.selected = row ("C06_NEW.wav"); br.loadSelected(); pump (2); answerLoad (ed, 0);
        const auto& k = song.instruments[0];
        const bool keptOk = k.data.size() == 12345 && k.name == "C06_NEW" && k.volume == 20 && k.outDb == -6.0f && k.eq.band[0].used && song.mixer.inst[0][0].type == prv::FxType::Drive
                            && pr.history.undoCount() == u + 1 && ed.statusText.contains ("SETTINGS KEPT");
        pr.history.undo(); ed.refreshAll(); pump (2);
        const bool keptUndone = same (song.instruments[0]);
        // CLEAR: the new sample as a new instrument - VOL, OUT, EQ and its inserts as new; one undo step brings them all back
        br.selected = row ("C06_NEW.wav"); br.loadSelected(); pump (2); answerLoad (ed, 1);
        const auto& n = song.instruments[0];
        const bool clearedOk = n.data.size() == 12345 && n.volume == 64 && n.outDb == 0.0f && ! n.eq.band[0].used && song.mixer.inst[0][0].type == prv::FxType::None
                               && pr.history.undoCount() == u + 1 && ed.statusText.contains ("A NEW INSTRUMENT");
        pr.history.undo(); pr.updateMixerEffects(); ed.refreshAll(); pump (2);
        const bool clearedUndone = same (song.instruments[0]);
        // a file that can't be read: an error, no question, the instrument untouched
        br.selected = row ("C06_BROKEN.wav"); const bool brokenLoaded = br.loadSelected(); pump (2);
        const bool brokenOk = ! brokenLoaded && ! c.isVisible() && same (song.instruments[0]) && pr.history.undoCount() == u;
        // an empty instrument: no question
        int empty = -1; for (int i = 8; i < prv::kMaxInstruments && empty < 0; ++i) if (! song.instruments[(size_t) i].hasData() && ! song.instruments[(size_t) i].isPlugin()) empty = i;
        st.instrument = std::max (0, empty); ed.refreshAll();
        br.selected = row ("C06_NEW.wav"); br.loadSelected(); pump (2);
        const bool emptyOk = empty >= 0 && ! c.isVisible() && song.instruments[(size_t) empty].data.size() == 12345;
        // a built-in synth over the sample: KEEP - the TG 101 with VOL / OUT / EQ / the insert kept, and no sample left playing beside it
        st.instrument = 0; ed.refreshAll();
        ed.makeBuiltinSynth (prv::kTg101Key); pump (2);
        const bool synthAsked = c.isVisible() && c.getTitle().contains ("TG 101");
        answerLoad (ed, 0);
        const auto& sy = song.instruments[0];
        const bool synthKept = synthAsked && sy.isPlugin() && sy.pluginKey == prv::kTg101Key && ! sy.hasData() && sy.volume == 20 && sy.outDb == -6.0f && sy.eq.band[0].used
                               && song.mixer.inst[0][0].type == prv::FxType::Drive;
        pr.history.undo(); pr.updateMixerEffects(); ed.refreshAll(); pump (2);
        const bool synthUndone = same (song.instruments[0]);
        dir.deleteRecursively();
        check (occupied && asked && cancelled, "C06: a sample over instrument 01 (a sample with VOL 20, OUT -6, EQ, an insert) asks - KEEP / CLEAR / CANCEL, nothing changed while asking "
               + juce::String (asked ? "yes" : "NO") + "; CANCEL: as it was, no undo step " + (cancelled ? "yes" : "NO"));
        check (keptOk && keptUndone, "C06: KEEP SETTINGS & LOAD - the new sample, VOL / OUT / EQ / the insert kept, one undo step " + juce::String (keptOk ? "yes" : "NO") + "; undone " + (keptUndone ? "yes" : "NO"));
        check (clearedOk && clearedUndone, "C06: CLEAR SETTINGS & LOAD - a new instrument (VOL 64, OUT 0, no EQ, no inserts), one undo step " + juce::String (clearedOk ? "yes" : "NO") + "; undone, the insert too " + (clearedUndone ? "yes" : "NO"));
        check (brokenOk && emptyOk, "C06: a file that can't be read - an error, no question, untouched " + juce::String (brokenOk ? "yes" : "NO") + "; an empty instrument loads without asking " + (emptyOk ? "yes" : "NO"));
        check (synthKept && synthUndone, "C06: a built-in synth (TG 101) over the sample asks; KEEP - its VOL / OUT / EQ / insert kept, no sample left beside it " + juce::String (synthKept ? "yes" : "NO")
               + "; undone " + (synthUndone ? "yes" : "NO"));
    }
    // ---- PW.4 C11 (the owner's failed test 36): each side section's own keys work, and nothing reaches the hidden pattern. Keys go the
    // way the window's peer sends them - from the component that has the keyboard after a real click on a control inside the section
    // (or the section, headless), up through its parents. BLOCK: Up / Down step the block, stopped and while the song plays (FOLLOW on
    // and off). INSTRUMENTS: Delete asks before clearing (CANCEL keeps it), Up / Down pick; neither touches the pattern
    static void c11Focus()
    {
        line ("PW.4 C11: KEYBOARD FOCUS - THE BLOCK SECTION'S ARROWS AND THE INSTRUMENTS LIST'S DELETE (POLAR 1440 x 940)");
        using K = juce::KeyPress;
        using V = PaulaProcessor::EditorState::View;
        using F = PaulaProcessor::FocusSection;
        auto cellsOf = [] (const prv::Song& song) { uint64_t h = 1469598103934665603ull; for (const auto& bl : song.blocks) for (int l = 0; l < bl.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& x = bl.at (l, t); for (int y : { (int) x.note, (int) x.instr, (int) x.cmd, (int) x.param, (int) x.cmd2, (int) x.param2 }) h = (h ^ (uint64_t) (y + 1)) * 1099511628211ull; } return h; };
        auto keyFrom = [] (juce::Component& section, const K& k)
        {
            juce::Component* from = &section;
            if (auto* fc = juce::Component::getCurrentlyFocusedComponent(); fc != nullptr && (fc == &section || section.isParentOf (fc))) from = fc;
            return route (*from, k);
        };
        for (int playing = 0; playing < 3; ++playing)   // (stopped; playing with FOLLOW; playing without)
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
            st.editMode = true; st.seqPos = 0; st.block = song.sequence[0]; st.line = 10; st.track = 1; st.column = 0;
            st.follow = playing == 1;
            ed.setView (V::Pattern); ed.refreshAll(); ed.resized(); pump (5);
            if (playing > 0) { ed.playSongBtn.triggerClick(); pump (20); }
            // a real click on a control inside the BLOCK section (its LINES box), as the window delivers it: FocusClicks first
            auto& bp = ed.blockPanel;
            juce::Component* inside = &bp;
            for (auto* c : bp.getChildren()) if (c->isVisible() && dynamic_cast<prv::ui::NumberBox*> (c) != nullptr) { inside = c; break; }
            ed.focusClicks.mouseDown (mouseAt (*inside, inside->getLocalBounds().getCentre().toFloat()));
            pump (2);
            const int nBlocks = (int) song.blocks.size();
            const int b0 = st.block, l0 = st.line, t0 = st.track; const uint64_t c0 = cellsOf (song);
            keyFrom (bp, K (K::downKey)); ed.refreshAll(); pump (2);
            const int afterDown = st.block;
            keyFrom (bp, K (K::upKey)); ed.refreshAll(); pump (2);
            const int afterUp = st.block;
            const bool blockOk = st.focus == F::Block && nBlocks > 1 && afterDown == std::min (b0 + 1, nBlocks - 1) && afterUp == b0 && cellsOf (song) == c0 && st.track == t0
                                 && (playing != 1 || (! st.follow && ed.statusText.contains ("FOLLOW OFF")));   // (FOLLOW let go while the song plays on)
            const juce::String state = "focus " + juce::String ((int) st.focus) + ", blocks " + juce::String (nBlocks) + ", block " + juce::String (b0) + " -> Down " + juce::String (afterDown) + " -> Up " + juce::String (afterUp)
                                       + ", line " + juce::String (l0) + " -> " + juce::String (st.line) + ", notes " + (cellsOf (song) == c0 ? "unchanged" : "CHANGED") + ", clicked " + juce::String (typeid (*inside).name());
            check (blockOk, juce::String (playing == 0 ? "stopped" : playing == 1 ? "playing, FOLLOW on" : "playing, FOLLOW off") + ": BLOCK section - Down / Up step the block (" + (blockOk ? "yes" : "NO") + "; " + state + ")");
            if (playing > 0) { ed.stopBtn.triggerClick(); pump (5); }
        }
        // INSTRUMENTS: a click in the list, then Delete (and the Mac's Delete key, Backspace): asked, CANCEL keeps it, CLEAR clears it
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
            st.editMode = true; st.line = 0; st.track = 0; st.instrument = 0;
            ed.setView (V::Pattern); ed.refreshAll(); ed.resized(); pump (5);
            juce::StringArray asked; std::function<void (int)> answer;
            auto saved = prv::ui::menuHook();
            prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked = names; answer = f; };
            auto& list = ed.instruments.listComponent();
            ed.focusClicks.mouseDown (mouseAt (list, { 20.0f, 10.0f }));
            pump (2);
            const bool had = song.instruments[0].hasData() || song.instruments[0].isPlugin();
            const uint64_t c0 = cellsOf (song); const int l0 = st.line;
            keyFrom (list, K (K::deleteKey)); pump (2);
            const bool askedFirst = asked.size() == 2 && asked[0].startsWith ("CLEAR INSTRUMENT 01") && (song.instruments[0].hasData() || song.instruments[0].isPlugin()) == had;
            if (answer) answer (1);
            const bool kept = (song.instruments[0].hasData() || song.instruments[0].isPlugin()) == had && cellsOf (song) == c0 && st.line == l0;
            asked.clear(); answer = nullptr;
            const int u = r.proc->history.undoCount();
            keyFrom (list, K (K::backspaceKey)); pump (2);
            if (answer) answer (0);
            const bool cleared = asked.size() == 2 && ! song.instruments[0].hasData() && ! song.instruments[0].isPlugin() && r.proc->history.undoCount() == u + 1 && cellsOf (song) == c0;
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            const bool back = (song.instruments[0].hasData() || song.instruments[0].isPlugin()) == had;
            keyFrom (list, K (K::downKey)); pump (2);
            const bool picks = st.instrument == 1 && cellsOf (song) == c0 && st.line == l0;
            prv::ui::menuHook() = saved;
            check (had && askedFirst && kept && cleared && back && picks && st.focus == F::Instruments,
                   juce::String ("INSTRUMENTS list - Delete asks first ") + (askedFirst ? "yes" : "NO") + "; CANCEL keeps it, the pattern untouched " + (kept ? "yes" : "NO")
                   + "; the Mac's Delete key + CLEAR empties it in one undo step " + (cleared ? "yes" : "NO") + "; undone " + (back ? "yes" : "NO") + "; Down picks the next " + (picks ? "yes" : "NO")
                   + " (focus " + juce::String ((int) st.focus) + ")");
        }
    }
    // ---- PW-WP1 items 23 + 49 (PF-041): the instrument lane highlighted on its own (Shift+Up / Down in its numbers, a drag or shift+click
    // in them), CHANGE INSTRUMENT... first on its right-click, Up / Down step its numbers; CHANGE INSTRUMENT... / TRANSPOSE... on the
    // highlighted notes, Cmd+Up / Down transpose a highlight (the track without one, as before). Each one undo step; notes, OFFs and the
    // FX columns untouched by the lane, instruments untouched by a transpose
    static void patternLanes (const juce::File& out)
    {
        line ("PW-WP1 items 23 + 49 (PF-041): THE INSTRUMENT LANE, CHANGE INSTRUMENT, TRANSPOSE A HIGHLIGHT (POLAR 1440 x 940)");
        using K = juce::KeyPress;
        using M = juce::ModifierKeys;
        Rig r (22, 1440, 940);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song;
        auto& pat = ed.pattern;
        st.editMode = true; st.seqPos = 0; st.block = song.sequence[0]; st.line = 0; st.track = 1; st.column = 0;
        ed.refreshAll(); ed.resized(); pump (3);
        const int blk = song.safeBlock (st.block);
        pr.withLock ([&] {
            auto& b = song.blocks[(size_t) blk];
            for (int l = 0; l < b.lines; ++l) for (int t : { 1, 2 }) b.at (l, t) = prv::Cell {};
            for (int l = 0; l < 8; ++l) { auto& c = b.at (l, 1); c.note = (uint8_t) (37 + l); c.instr = (uint8_t) (l % 2 == 0 ? 1 : 2); c.cmd = 0xC; c.param = (uint8_t) (0x20 + l); }
            b.at (8, 1).note = prv::kNoteOff;
            b.at (9, 1).note = 49;                                 // (a note without a number: plays the track's last instrument)
            b.at (10, 1).cmd = 0xC; b.at (10, 1).param = 0x40;     // (a command alone)
            for (int l = 0; l < 4; ++l) { auto& c = b.at (l, 2); c.note = (uint8_t) (61 + l); c.instr = 3; }
        });
        auto& b = song.blocks[(size_t) blk];
        auto hash = [&] (bool withInstr, bool withNotes) { uint64_t h = 1469598103934665603ull; for (int l = 0; l < b.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& c = b.at (l, t);
                         for (int x : { withNotes ? (int) c.note : 0, withInstr ? (int) c.instr : 0, (int) c.cmd, (int) c.param, (int) c.cmd2, (int) c.param2 }) h = (h ^ (uint64_t) (x + 1)) * 1099511628211ull; } return h; };
        const uint64_t all0 = hash (true, true), rest0 = hash (false, true), instrCmd0 = hash (true, false);
        auto instrs = [&] (int t, int l0, int l1) { juce::String s; for (int l = l0; l <= l1; ++l) s << juce::String::toHexString ((int) b.at (l, t).instr).paddedLeft ('0', 2) << (l < l1 ? " " : ""); return s; };
        auto notes = [&] (int t, int l0, int l1) { juce::String s; for (int l = l0; l <= l1; ++l) s << (int) b.at (l, t).note << (l < l1 ? " " : ""); return s; };
        auto undoAll = [&] (int to) { while (pr.history.undoCount() > to) pr.history.undo(); pump (2); };
        const int u0 = pr.history.undoCount();

        // (1) Shift+Down in the instrument numbers marks that lane, line by line; in the note column it doesn't (the planted control)
        st.column = 1; st.line = 0; st.track = 1;
        for (int i = 0; i < 9; ++i) pat.keyPressed (K (K::downKey, M::shiftModifier, 0));
        int sb = -1, sl0 = -1, sl1 = -1, st0 = -1, st1 = -1;
        const bool area = pat.selectionArea (sb, sl0, sl1, st0, st1);
        check (pat.instrumentSelection() && area && sl0 == 0 && sl1 == 9 && st0 == 1 && st1 == 1 && st.line == 9,
               "Shift+Down x9 in the instrument numbers (track 2, line 00): the instrument lane alone, lines 00-09 (lane " + juce::String ((int) pat.instrumentSelection())
               + ", lines " + juce::String (sl0) + "-" + juce::String (sl1) + ", tracks " + juce::String (st0) + "-" + juce::String (st1) + ", cursor " + juce::String (st.line) + ")");
        pat.clearSelection(); st.column = 0; st.line = 0;
        for (int i = 0; i < 3; ++i) pat.keyPressed (K (K::downKey, M::shiftModifier, 0));
        check (! pat.instrumentSelection(), "planted control: the same keys in the note column don't make an instrument-lane highlight (as before)");
        pat.clearSelection(); st.line = 0; st.column = 1;
        for (int i = 0; i < 9; ++i) pat.keyPressed (K (K::downKey, M::shiftModifier, 0));
        snapTo (ed, out, "pw_wp1_item23_instrument_lane_selected_1440.png");

        // (2) Down / Up step the highlighted numbers (as the INSTRUMENTS list: Down the next one); the OFF and the note without a number keep none
        pat.keyPressed (K (K::downKey));
        const juce::String stepped = instrs (1, 0, 10);
        const bool down1 = stepped == "02 03 02 03 02 03 02 03 00 00 00" && hash (false, true) == rest0 && pr.history.undoCount() == u0 + 1
                           && ed.statusText.contains ("INSTRUMENT +1 ON 8 NOTES");
        check (down1, "Down: each highlighted number +1, one undo step, notes / OFF / commands untouched (" + stepped + "; said: " + ed.statusText + ")");
        pat.keyPressed (K (K::upKey));
        pat.keyPressed (K (K::upKey));
        const juce::String floor1 = instrs (1, 0, 7);
        const bool followed = st.instrument == 0;
        pat.keyPressed (K (K::upKey));
        const bool stops = ed.statusText.contains ("CAN'T GO FURTHER") && instrs (1, 0, 7) == floor1;
        check (floor1 == "01 01 01 01 01 01 01 01" && followed && stops,
               "Up stops at 01 (no wrap), the INSTRUMENTS list follows when the highlight is one instrument (" + floor1 + ", selected " + juce::String (st.instrument + 1) + "; said: " + ed.statusText + ")");
        pat.keyPressed (K (K::downKey));
        check (st.instrument == 1 && instrs (1, 0, 7) == "02 02 02 02 02 02 02 02", "... Down again: all 02, and the list follows to 02");
        undoAll (u0);
        check (hash (true, true) == all0, "UNDO puts every number back");

        // (3) the right-click inside the lane: CHANGE INSTRUMENT... first; its list sets every highlighted note (and the note with no number)
        pat.clearSelection(); st.line = 0; st.column = 1;
        pat.selectInstrumentRange (0, 10, 1, 1);
        ed.resized(); pump (2);
        pat.mouseDown (mouseAt (pat, pat.cellCentre (3, 1, 1), M (M::rightButtonModifier | M::popupMenuClickModifier)));
        pump (2);
        const auto laneMenu = ed.choice.answers();
        const bool laneAsked = ed.choice.isVisible() && ed.choice.question() == "THE HIGHLIGHTED INSTRUMENT NUMBERS" && laneMenu.size() >= 4 && laneMenu[0] == "CHANGE INSTRUMENT...";
        if (laneAsked) snapTo (ed, out, "pw_wp1_item23_instrument_lane_menu_1440.png");
        check (laneAsked, "right-click in the highlighted lane: THE HIGHLIGHTED INSTRUMENT NUMBERS, CHANGE INSTRUMENT... first (" + laneMenu.joinIntoString (" | ") + ")");
        std::vector<int> pick;
        for (int i = 0; i < prv::kMaxInstruments; ++i) { const auto& in = song.instruments[(size_t) i]; if (in.hasData() || in.isPlugin()) pick.push_back (i); }
        const int target = pick.size() >= 3 ? pick[2] : (pick.empty() ? -1 : pick.back());
        if (laneAsked) ed.choice.choose (0);
        pump (2);
        const auto list = ed.choice.answers();
        const bool listAsked = ed.choice.isVisible() && ed.choice.question() == "CHANGE THE HIGHLIGHTED NOTES' INSTRUMENT TO..." && list.size() == (int) pick.size();
        if (listAsked) snapTo (ed, out, "pw_wp1_item49_change_instrument_list_1440.png");
        int wantN = 0;   // (how many notes the change should report: those with a number or a note that don't play the target already)
        for (int l = 0; l <= 10; ++l) { const auto& c = b.at (l, 1); if ((c.instr != 0 || (c.note > 0 && c.note <= prv::kNoteMax)) && c.instr != target + 1) ++wantN; }
        if (listAsked && target >= 0) ed.choice.choose (std::min (2, (int) pick.size() - 1));
        pump (2);
        const auto hex = juce::String::toHexString (target + 1).toUpperCase().paddedLeft ('0', 2).toLowerCase();
        const juce::String set = instrs (1, 0, 10);
        const juce::String want = juce::String::repeatedString (hex + " ", 8) + "00 " + hex + " 00";
        const bool changedAll = listAsked && target >= 0 && set == want && hash (false, true) == rest0 && pr.history.undoCount() == u0 + 1 && st.instrument == target
                                && ed.statusText.contains (juce::String (wantN) + " NOTES NOW PLAY");
        check (changedAll, "CHANGE INSTRUMENT... (the list of instruments with something in them): lines 00-07 and the note with no number take " + hex.toUpperCase()
                               + ", the OFF and the command line none, one undo step, the list follows (" + set + "; said: " + ed.statusText + ")");
        undoAll (u0);
        check (hash (true, true) == all0, "UNDO puts them back");

        // (4) Delete in the lane: the numbers alone (the notes kept); the same key on a note highlight clears the notes too (control)
        pat.selectInstrumentRange (0, 9, 1, 1);
        pat.keyPressed (K (K::deleteKey));
        const bool laneCleared = instrs (1, 0, 9) == "00 00 00 00 00 00 00 00 00 00" && hash (false, true) == rest0;
        undoAll (u0);
        pat.selectRange (0, 9, 1, 0, 1, 0);
        pat.keyPressed (K (K::deleteKey));
        const bool notesCleared = notes (1, 0, 7) == "0 0 0 0 0 0 0 0";
        undoAll (u0);
        check (laneCleared && notesCleared && hash (true, true) == all0, "Delete in the lane clears its numbers alone (notes and commands kept); on a note highlight the notes go too (control)");

        // (5) copy / paste the lane: the numbers alone land on another track's notes, and the pasted area is the lane again
        pat.selectInstrumentRange (0, 3, 1, 1);
        pat.copySelection (false);
        st.track = 2; st.line = 0;
        pat.pasteSelection();
        const bool pasted = instrs (2, 0, 3) == "01 02 01 02" && notes (2, 0, 3) == "61 62 63 64" && pat.instrumentSelection() && hash (false, true) == rest0;
        check (pasted, "copy the lane (track 2), paste on track 3: its numbers alone (" + instrs (2, 0, 3) + "), track 3's notes kept (" + notes (2, 0, 3) + "), the lane highlighted");
        undoAll (u0); st.track = 1;

        // (6) a drag in the instrument numbers highlights the lane; alt+drag moves the numbers alone
        pat.clearSelection();
        auto ev = [&] (juce::Point<float> at, juce::Point<float> down, juce::ModifierKeys mods, bool dragged)
        { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, mods, 0, 0, 0, 0, 0, &pat, &pat, juce::Time::getCurrentTime(), down, juce::Time::getCurrentTime(), 1, dragged); };
        const auto left = M (M::leftButtonModifier);
        const auto d0 = pat.cellCentre (0, 1, 1), d1 = pat.cellCentre (3, 1, 2);
        pat.mouseDown (ev (d0, d0, left, false));
        pat.mouseDrag (ev (d1, d0, left, true));
        pat.mouseUp (ev (d1, d0, M(), true)); pump (2);
        const bool dragLane = pat.instrumentSelection() && pat.selectionArea (sb, sl0, sl1, st0, st1) && sl0 == 0 && sl1 == 3 && st0 == 1 && st1 == 1;
        const auto m0 = pat.cellCentre (1, 1, 1), m1 = pat.cellCentre (12, 1, 1);
        const auto alt = M (M::leftButtonModifier | M::altModifier);
        pat.mouseDown (ev (m0, m0, alt, false));
        pat.mouseDrag (ev (m1, m0, alt, true));
        pat.mouseUp (ev (m1, m0, M(), true)); pump (2);
        const bool moved = instrs (1, 0, 3) == "00 00 00 00" && instrs (1, 11, 14) == "01 02 01 02" && notes (1, 0, 3) == "37 38 39 40" && notes (1, 11, 14) == "0 0 0 0"
                           && hash (false, true) == rest0 && pr.history.undoCount() == u0 + 1;
        check (dragLane && moved, "a drag in the numbers highlights the lane (" + juce::String ((int) dragLane) + "); ALT+DRAG moves the numbers alone, lines 00-03 to 11-14 (" + instrs (1, 0, 3)
                                    + " / " + instrs (1, 11, 14) + "), the notes stay, one undo step");
        undoAll (u0);

        // (7) TRANSPOSE: Cmd+Up / Cmd+Shift+Down on a note highlight move its notes alone (instruments, OFF, commands kept); without a
        // highlight Cmd+Up transposes the whole track (as before); the lane on its own transposes nothing
        pat.selectRange (0, 3, 1, 0, 1, 0);
        pat.keyPressed (K (K::upKey, M::commandModifier, 0));
        const bool part = notes (1, 0, 9) == "38 39 40 41 41 42 43 44 127 49" && hash (true, false) == instrCmd0 && pr.history.undoCount() == u0 + 1;
        const bool keptInstr = instrs (1, 0, 10) == "01 02 01 02 01 02 01 02 00 00 00";
        pat.keyPressed (K (K::downKey, M (M::commandModifier | M::shiftModifier), 0));
        const bool octave = notes (1, 0, 3) == "26 27 28 29" && notes (1, 4, 7) == "41 42 43 44";
        check (part && keptInstr && octave && ed.statusText.contains ("TRANSPOSED 4 NOTES -12"),
               "Cmd+Up on lines 00-03: those notes +1 alone (" + notes (1, 0, 9) + "), their instruments kept; Cmd+Shift+Down -12 (said: " + ed.statusText + ")");
        undoAll (u0);
        pat.clearSelection();
        pat.keyPressed (K (K::upKey, M::commandModifier, 0));
        const bool trackWide = notes (1, 0, 9) == "38 39 40 41 42 43 44 45 127 50";
        undoAll (u0);
        pat.selectInstrumentRange (0, 9, 1, 1);
        const int laneMoved = pat.transposeSelection (5);
        pat.keyPressed (K (K::upKey, M::commandModifier, 0));
        check (trackWide && laneMoved == 0 && hash (true, true) == all0 && ed.statusText.contains ("HIGHLIGHT NOTES TO TRANSPOSE"),
               "control: with no highlight Cmd+Up transposes the whole track as before; the lane alone transposes nothing (Cmd+Up says why)");
        // TRANSPOSE... from the highlighted notes' right-click (appended at its end: the earlier answers keep their places)
        pat.selectRange (0, 9, 1, 0, 1, 0);
        ed.resized(); pump (2);
        pat.mouseDown (mouseAt (pat, pat.cellCentre (2, 1, 0), M (M::rightButtonModifier | M::popupMenuClickModifier)));
        pump (2);
        const auto noteMenu = ed.choice.answers();
        const bool appended = ed.choice.isVisible() && ed.choice.question() == "THE HIGHLIGHTED NOTES" && noteMenu.size() == 16 && noteMenu[0] == "BOUNCE: NO FX"
                              && noteMenu[4] == "EFFECT COMMANDS..." && noteMenu[12].startsWith ("CHANGE INSTRUMENT...") && noteMenu[13].startsWith ("TRANSPOSE...")
                              && noteMenu[14].startsWith ("TRIPLETS...") && noteMenu[15].startsWith ("MUTE / UNMUTE THE NOTES");   // (items 27 / 24 appended after them)
        check (appended, "the highlighted notes' menu: CHANGE INSTRUMENT... and TRANSPOSE... appended, the earlier answers where they were (" + juce::String (noteMenu.size()) + " answers)");
        if (appended) { ed.choice.choose (13); pump (2); }
        const bool tAsked = ed.choice.isVisible() && ed.choice.question().startsWith ("TRANSPOSE THE HIGHLIGHTED NOTES BY");
        if (tAsked) { snapTo (ed, out, "pw_wp1_item49_transpose_1440.png"); ed.choice.choose (1); pump (2); }   // (+7)
        check (tAsked && notes (1, 0, 9) == "44 45 46 47 48 49 50 51 127 56" && instrs (1, 0, 10) == "01 02 01 02 01 02 01 02 00 00 00" && pr.history.undoCount() == u0 + 1,
               "TRANSPOSE... +7: every highlighted note +7, the OFF kept, instruments kept, one undo step (" + notes (1, 0, 9) + ")");
        undoAll (u0);
        // CHANGE INSTRUMENT... from the notes' menu too
        pat.selectRange (0, 3, 1, 0, 1, 0);
        pat.mouseDown (mouseAt (pat, pat.cellCentre (1, 1, 0), M (M::rightButtonModifier | M::popupMenuClickModifier)));
        pump (2);
        if (ed.choice.isVisible() && ed.choice.answers().size() == 16) { ed.choice.choose (12); pump (2); }
        if (ed.choice.isVisible() && ed.choice.question() == "CHANGE THE HIGHLIGHTED NOTES' INSTRUMENT TO...") { ed.choice.choose (0); pump (2); }
        const auto h0 = juce::String::toHexString (pick.empty() ? 0 : pick[0] + 1).paddedLeft ('0', 2);
        check (! pick.empty() && instrs (1, 0, 4) == h0 + " " + h0 + " " + h0 + " " + h0 + " 01" && hash (false, true) == rest0,
               "CHANGE INSTRUMENT... from the notes' menu: lines 00-03 take " + h0.toUpperCase() + ", line 04 keeps 01 (" + instrs (1, 0, 4) + ")");
        undoAll (u0);

        // (8) the lane's highlight is drawn on its two digits alone (every changed pixel between them), and it isn't the note highlight;
        // the same cursor for all three pictures
        st.line = 12; st.track = 0; st.column = 0;
        auto picture = [&] { pat.repaint(); return pat.createComponentSnapshot (pat.getLocalBounds(), true, 1.0f); };
        pat.clearSelection();                    const auto nonePic = picture();
        pat.selectInstrumentRange (0, 9, 1, 1);  const auto lanePic = picture();
        snapTo (ed, out, "pw_wp1_item23_AFTER_drag_in_the_numbers_1440.png");
        // (before items 23 + 49 the same drag highlighted notes and numbers together - the group-0 highlight, whose drawing is unchanged)
        pat.selectRange (0, 9, 1, 0, 1, 0);      const auto notePic = picture();
        snapTo (ed, out, "pw_wp1_item23_BEFORE_drag_in_the_numbers_1440.png");
        // (inside track 2's own column: any highlight drops the cursor track's column glow on track 1, as it always has)
        const float c1 = pat.cellCentre (0, 1, 1).x, c2 = pat.cellCentre (0, 1, 2).x, cw = c2 - c1;
        const int slotX0 = (int) (pat.cellCentre (0, 1, 0).x - cw), slotX1 = (int) (pat.cellCentre (0, 2, 0).x - cw);
        juce::Rectangle<int> box;
        int vsNone = 0, vsNotes = 0;
        for (int y = 0; y < lanePic.getHeight(); ++y)
            for (int x = slotX0; x < slotX1; ++x)
            {
                if (lanePic.getPixelAt (x, y) != nonePic.getPixelAt (x, y)) { ++vsNone; box = box.isEmpty() ? juce::Rectangle<int> (x, y, 1, 1) : box.getUnion ({ x, y, 1, 1 }); }
                if (lanePic.getPixelAt (x, y) != notePic.getPixelAt (x, y)) ++vsNotes;
            }
        const bool onDigits = vsNone > 50 && box.getX() >= c1 - cw && box.getRight() <= c2 + cw && vsNotes > 50;
        check (onDigits, "in track 2's column (x " + juce::String (slotX0) + "-" + juce::String (slotX1) + ") the lane highlight is drawn on its two instrument digits alone (changed x " + juce::String (box.getX()) + "-" + juce::String (box.getRight())
                         + ", digits " + juce::String (c1 - cw * 0.5f, 0) + "-" + juce::String (c2 + cw * 0.5f, 0) + "; " + juce::String (vsNone) + " pixels) and isn't the note highlight ("
                         + juce::String (vsNotes) + " pixels differ)");
        check (hash (true, true) == all0 && pr.history.undoCount() == u0, "after every UNDO: the block exactly as it was");
    }

    // ---- PW-WP1 item 42 (PF-050): CLONE IN PLACE on several highlighted positions - each its own copy, one undo step, all or nothing
    static void cloneRange (const juce::File& out)
    {
        line ("PW-WP1 item 42 (PF-050): CLONE IN PLACE ON THE HIGHLIGHTED POSITIONS (POLAR 1440 x 940)");
        Rig r (22);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song; auto& sq = ed.sequence;
        pr.withLock ([&] { song.sequence = { 0, 1, 0, 2, 0 }; });
        st.seqPos = 0; ed.refreshAll(); pump (3);
        auto blockHash = [&] (int b) { uint64_t h = 1469598103934665603ull; const auto& k = song.blocks[(size_t) b]; for (int l = 0; l < k.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& c = k.at (l, t);
                             for (int x : { (int) c.note, (int) c.instr, (int) c.cmd, (int) c.param, (int) c.cmd2, (int) c.param2 }) h = (h ^ (uint64_t) (x + 1)) * 1099511628211ull; } return h ^ (uint64_t) k.lines; };
        auto sounds = [&] { std::vector<uint64_t> v; for (int p : song.sequence) v.push_back (blockHash (song.safeBlock (p))); return v; };
        auto seqText = [&] { juce::String s; for (size_t i = 0; i < song.sequence.size(); ++i) s << song.sequence[i] << (i + 1 < song.sequence.size() ? " " : ""); return s; };
        const auto sound0 = sounds(); const auto seq0 = song.sequence; const auto nBlocks0 = song.blocks.size();
        const int u0 = pr.history.undoCount();
        // the planted control first: with no highlight it clones the one position (as before)
        sq.seqOps().select (2, 2); ed.refreshAll(); pump (1);
        sq.cloneInPlaceBtn.triggerClick(); settle(); ed.refreshAll(); pump (2);
        const bool one = song.sequence[2] != 0 && song.sequence[0] == 0 && song.sequence[4] == 0 && song.sequence[1] == 1 && song.sequence[3] == 2 && sounds() == sound0;
        check (one, "planted control: no highlight - CLONE IN PLACE gives position 002 alone its own copy, as before (" + seqText() + ")");
        while (pr.history.undoCount() > u0) pr.history.undo();
        ed.refreshAll(); pump (2);
        // the highlight 001-003: the menu line says so; the key clones every one
        sq.seqOps().select (1, 3); ed.refreshAll(); pump (1);
        const auto lines = prv::ui::SeqEditor::sharedMenuLines() (2);
        const bool menuSays = ! lines.empty() && lines.front().name == "CLONE IN PLACE (EACH HIGHLIGHTED POSITION ITS OWN COPY)";
        snapTo (ed, out, "pw_wp1_item42_BEFORE_clone_highlight_1440.png");
        sq.cloneInPlaceBtn.triggerClick(); settle(); ed.refreshAll(); pump (2);
        snapTo (ed, out, "pw_wp1_item42_AFTER_clone_highlight_1440.png");
        const auto& s = song.sequence;
        const bool own = s.size() == 5 && s[0] == 0 && s[4] == 0 && s[1] != 1 && s[2] != 0 && s[3] != 2 && s[1] != s[2] && s[2] != s[3] && s[1] != s[3]
                         && (int) song.blocks.size() >= (int) nBlocks0 && sounds() == sound0 && pr.history.undoCount() == u0 + 1
                         && ed.statusText.startsWith ("POSITIONS 001-003 NOW PLAY THEIR OWN COPIES") && st.block == s[(size_t) st.seqPos];
        check (menuSays && own, "highlight 001-003: the right-click line reads EACH HIGHLIGHTED POSITION ITS OWN COPY (" + juce::String ((int) menuSays) + "); CLONE IN PLACE gives each its "
                                "own copy (" + seqText() + "), the song sounds the same, one undo step (said: " + ed.statusText + ")");
        // the copies are separate: one changed, the others (and block 0's other positions) not
        const int c1 = s[1], c2 = s[2];
        pr.withLock ([&] { song.blocks[(size_t) c2].at (0, 0).note = 77; });
        const bool separate = song.blocks[(size_t) c1].at (0, 0).note != 77 && song.blocks[0].at (0, 0).note != 77;
        pr.withLock ([&] { song.blocks[(size_t) c2].at (0, 0).note = song.blocks[0].at (0, 0).note; });
        pr.history.undo(); ed.refreshAll(); pump (2);
        check (separate && song.sequence == seq0 && song.blocks.size() == nBlocks0 && sounds() == sound0, "the copies are separate; UNDO puts the song back (" + seqText() + ")");
        // all or nothing: room for fewer blocks than positions - nothing changes, nothing on the undo list, the status line says why
        const auto blocks1 = song.blocks;
        pr.withLock ([&] {
            while ((int) song.blocks.size() < prv::kMaxBlocks - 2) { prv::Block b; b.at (0, 0).note = 1; song.blocks.push_back (b); }
            for (auto& b : song.blocks) if (b.at (0, 0).note == 0 && b.at (0, 0).cmd == 0) b.at (63, 15).cmd = 0xF;   // (no unused empty block to reuse)
        });
        const auto seqFull = song.sequence; const auto nFull = song.blocks.size();
        sq.seqOps().select (1, 3); ed.refreshAll(); pump (1);
        sq.cloneInPlaceBtn.triggerClick(); settle(); ed.refreshAll(); pump (2);
        const bool refused = song.sequence == seqFull && song.blocks.size() == nFull && pr.history.undoCount() == u0 && ed.statusText.contains ("NOT ENOUGH FREE BLOCKS") && ed.statusText.endsWith ("NOTHING CHANGED");
        const juce::String whyRefused = "seq " + juce::String ((int) (song.sequence == seqFull)) + " blocks " + juce::String ((int) song.blocks.size()) + "/" + juce::String ((int) nFull)
                                        + " undo " + juce::String (pr.history.undoCount() - u0) + " said: " + ed.statusText;
        sq.seqOps().select (1, 2); ed.refreshAll(); pump (1);
        sq.cloneInPlaceBtn.triggerClick(); settle(); ed.refreshAll(); pump (2);
        const bool twoFit = (int) song.blocks.size() == prv::kMaxBlocks && pr.history.undoCount() == u0 + 1;
        check (refused && twoFit, "3 positions with room for 2: nothing changes, no undo step (" + whyRefused + "); 2 positions fit and clone (control: " + juce::String ((int) twoFit) + ")");
        pr.history.undo();
        pr.withLock ([&] { song.blocks = blocks1; });
    }

    // ---- PW-WP1 item 48 (PF-054): FILL an effect column - FADE its first value to its last, ALTERNATE its first two (the hi-hat's
    // accents every other hit) - on every line or on the notes only; each track on its own, one undo step; the note FILL as before
    static void fillCommands (const juce::File& out)
    {
        line ("PW-WP1 item 48 (PF-054): FILL - FADE / ALTERNATE AN EFFECT COLUMN (POLAR 1440 x 940)");
        Rig r (22, 1440, 940);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song;
        auto& pat = ed.pattern;
        st.editMode = true; st.seqPos = 0; st.block = song.sequence[0]; st.line = 0; st.track = 1; st.column = 0; st.showFx2 = false;
        ed.refreshAll(); ed.resized(); pump (3);
        const int blk = song.safeBlock (st.block);
        auto& b = song.blocks[(size_t) blk];
        auto setUp = [&] (bool fadeValues)
        {
            pr.withLock ([&] {
                for (int l = 0; l < b.lines; ++l) for (int t : { 1, 2 }) b.at (l, t) = prv::Cell {};
                for (int l = 0; l < 16; l += 2) for (int t : { 1, 2 }) { auto& c = b.at (l, t); c.note = (uint8_t) (49 + t); c.instr = 1; }   // (hits on the even lines)
                for (int t : { 1, 2 })
                {
                    if (fadeValues) { b.at (0, t).cmd = 0xC; b.at (0, t).param = 0x10; b.at (14, t).cmd = 0xC; b.at (14, t).param = 0x40; }
                    else { b.at (0, t).cmd = 0xC; b.at (0, t).param = 0x40; b.at (2, t).cmd = 0xC; b.at (2, t).param = 0x20; }
                }
            });
        };
        auto fx1 = [&] (int t, int l0, int l1) { juce::String s; for (int l = l0; l <= l1; ++l) { const auto& c = b.at (l, t); s << ((c.cmd == 0 && c.param == 0) ? juce::String ("---") : juce::String::toHexString ((int) c.cmd).toUpperCase() + juce::String::toHexString ((int) c.param).toUpperCase().paddedLeft ('0', 2)) << (l < l1 ? " " : ""); } return s; };
        auto notesInstr = [&] { uint64_t h = 1469598103934665603ull; for (int l = 0; l < b.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& c = b.at (l, t); for (int x : { (int) c.note, (int) c.instr }) h = (h ^ (uint64_t) (x + 1)) * 1099511628211ull; } return h; };
        auto fx2Hash = [&] { uint64_t h = 1469598103934665603ull; for (int l = 0; l < b.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) { const auto& c = b.at (l, t); for (int x : { (int) c.cmd2, (int) c.param2 }) h = (h ^ (uint64_t) (x + 1)) * 1099511628211ull; } return h; };
        auto undoAll = [&] (int to) { while (pr.history.undoCount() > to) pr.history.undo(); pump (2); };
        const int u0 = pr.history.undoCount();
        auto want = [] (int l, int la, int lb, int pa, int pb) { return juce::String ("C") + juce::String::toHexString ((int) std::lround (pa + (pb - pa) * (double) (l - la) / (lb - la))).toUpperCase().paddedLeft ('0', 2); };

        // (1) FADE on the notes: C10 at line 00, C40 at line 14; the hits between take the value in proportion, the lines between hits none
        setUp (true);
        const auto ni0 = notesInstr(); const auto fx2a = fx2Hash();
        pat.selectRange (0, 15, 1, 0, 1, 1);
        snapTo (ed, out, "pw_wp1_item48_BEFORE_fade_1440.png");
        const int n1 = pat.fillCommand (0, false, true);
        snapTo (ed, out, "pw_wp1_item48_AFTER_fade_on_the_notes_1440.png");
        juce::String exp1;
        for (int l = 0; l <= 15; ++l) exp1 << (l == 0 ? juce::String ("C10") : l == 14 ? juce::String ("C40") : (l % 2 == 0 ? want (l, 0, 14, 0x10, 0x40) : juce::String ("---"))) << (l < 15 ? " " : "");
        check (n1 == 6 && fx1 (1, 0, 15) == exp1 && notesInstr() == ni0 && fx2Hash() == fx2a && pr.history.undoCount() == u0 + 1 && ed.statusText.startsWith ("FADED FX1 C10 TO C40, LINES 0-14 (ON THE NOTES)"),
               "FADE ON THE NOTES: the 6 hits between take C10 -> C40 in proportion, the empty lines stay empty, notes / FX2 kept, one undo step (" + fx1 (1, 0, 15) + "; said: " + ed.statusText + ")");
        undoAll (u0);
        // (2) FADE every line: lines 01-13 all
        const int n2 = pat.fillCommand (0, false, false);
        juce::String exp2;
        for (int l = 0; l <= 15; ++l) exp2 << (l == 15 ? juce::String ("---") : want (l, 0, 14, 0x10, 0x40)) << (l < 15 ? " " : "");
        check (n2 == 13 && fx1 (1, 0, 15) == exp2 && ed.statusText.contains ("(EVERY LINE)"), "FADE EVERY LINE: lines 01-13 written in proportion (" + fx1 (1, 0, 15) + ")");
        undoAll (u0);
        // (3) refused: one value only, or the last value another command - nothing changes, no undo step
        pr.withLock ([&] { b.at (14, 1).cmd = 0x8; });
        const int n3 = pat.fillCommand (0, false, true);
        const bool refusedOther = n3 == 0 && pr.history.undoCount() == u0 && ed.statusText.startsWith ("FADE: PUT THE FIRST VALUE IN FX1");
        pr.withLock ([&] { b.at (14, 1).cmd = 0; b.at (14, 1).param = 0; });
        const int n3b = pat.fillCommand (0, true, true);
        const bool refusedOne = n3b == 0 && pr.history.undoCount() == u0 && ed.statusText.startsWith ("ALTERNATE: PUT TWO VALUES IN FX1");
        check (refusedOther && refusedOne, "refused with nothing changed: a FADE whose last value is another command; an ALTERNATE with one value (said: " + ed.statusText + ")");

        // (4) ALTERNATE on the notes (the hi-hat's accents): C40 on the first hit, C20 on the next - every other hit after them
        setUp (false);
        pat.selectRange (0, 15, 1, 0, 2, 1);
        snapTo (ed, out, "pw_wp1_item48_BEFORE_alternate_1440.png");
        const int n4 = pat.fillCommand (0, true, true);
        snapTo (ed, out, "pw_wp1_item48_AFTER_alternate_on_the_notes_1440.png");
        const juce::String exp4 = "C40 --- C20 --- C40 --- C20 --- C40 --- C20 --- C40 --- C20 ---";
        check (n4 == 16 && fx1 (1, 0, 15) == exp4 && fx1 (2, 0, 15) == exp4 && ed.statusText.contains ("ON 2 TRACKS") && pr.history.undoCount() == u0 + 1 && notesInstr() == ni0,
               "ALTERNATE ON THE NOTES on tracks 2 and 3: C40 / C20 every other hit, each track on its own, one undo step (" + fx1 (1, 0, 15) + "; said: " + ed.statusText + ")");
        undoAll (u0);
        const int n5 = pat.fillCommand (0, true, false);
        check (n5 == 32 && fx1 (1, 0, 3) == "C40 C20 C40 C20", "ALTERNATE EVERY LINE: every line from the first value (" + fx1 (1, 0, 7) + ")");
        undoAll (u0);

        // (5) FX2, shown: its own values; FX1 untouched
        st.showFx2 = true; ed.resized(); pump (2);
        pr.withLock ([&] { for (int t : { 1, 2 }) { b.at (0, t).cmd2 = 0x8; b.at (0, t).param2 = 0x00; b.at (12, t).cmd2 = 0x8; b.at (12, t).param2 = 0xC0; } });
        const auto fx1Before = fx1 (1, 0, 15);
        pat.selectRange (0, 15, 1, 0, 1, 2);
        const int n6 = pat.fillCommand (1, false, false);
        const bool fx2Faded = n6 == 11 && b.at (6, 1).cmd2 == 0x8 && b.at (6, 1).param2 == 0x60 && fx1 (1, 0, 15) == fx1Before;
        check (fx2Faded, "FX2 FADE EVERY LINE: 800 -> 8C0 over lines 00-12 (line 06: 8" + juce::String::toHexString ((int) b.at (6, 1).param2).toUpperCase() + "), FX1 untouched");
        undoAll (u0);

        // (6) the menus: the highlighted notes' FILL... opens the fill list - the note FILL first (as before), then FX1's four (FX2's when shown)
        juce::StringArray asked; std::vector<std::function<void (int)>> answers;
        auto saved = prv::ui::menuHook();
        prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)> f) { asked = names; asked.insert (0, t); answers = { f }; };
        st.showFx2 = false; ed.resized(); pump (2);
        pat.selectRange (0, 15, 1, 0, 1, 1);
        pat.showFillMenu();
        const auto fxHidden = asked;
        st.showFx2 = true; ed.resized(); pump (2);
        pat.selectRange (0, 15, 1, 0, 1, 2);
        pat.showFillMenu();
        const auto fxShown = asked;
        const bool menus = fxHidden.size() == 1 + 6 + 4 && fxHidden[1] == "EVERY LINE" && fxHidden[7] == "FX1: FADE ITS FIRST VALUE TO ITS LAST - EVERY LINE"
                           && fxHidden[9] == "FX1: ALTERNATE ITS FIRST TWO VALUES - ON THE NOTES" && fxShown.size() == 1 + 6 + 8 && fxShown[11].startsWith ("FX2: FADE");
        // the ALTERNATE ON THE NOTES line, picked
        setUp (false);
        pat.selectRange (0, 15, 1, 0, 1, 2);
        pat.showFillMenu();
        if (! answers.empty() && answers[0]) answers[0] (8);   // (index 8 of the list: FX1 ALTERNATE ON THE NOTES)
        pump (2);
        const bool picked = fx1 (1, 0, 15) == exp4;
        prv::ui::menuHook() = saved;
        check (menus && picked, "FILL's list: EVERY LINE ... 16 LINES first (as before), then FX1's FADE / ALTERNATE lines, FX2's when FX2 is shown (" + juce::String (fxHidden.size() - 1)
                                + " / " + juce::String (fxShown.size() - 1) + " lines); picking ALTERNATE ON THE NOTES does it (" + fx1 (1, 0, 7) + ")");
        undoAll (u0);
        // (7) planted control: the note FILL is unchanged - the first note every 4 lines, the lines between emptied
        setUp (false);
        pat.selectRange (0, 15, 1, 0, 1, 2);
        pat.fillEvery (4);
        const bool noteFill = b.at (4, 1).note == 50 && b.at (2, 1).note == 0 && b.at (4, 1).cmd == 0xC && b.at (4, 1).param == 0x40 && pr.history.undoCount() == u0 + 1;
        check (noteFill, "control: the note FILL (EVERY 4 LINES) as before - the first line copied every 4 lines with its effects, the lines between emptied");
        undoAll (u0);
        st.showFx2 = false;
    }

    // ---- PW-WP1 item 21 (PF-040): the shortcut audit's inventory - every action Cmd+K reaches on the main pages, with its key (or none).
    // A dump for docs/engineering/PW_WP1_SHORTCUT_AUDIT.md (UI2_ONLY=shortcutInventory; not part of the acceptance run)
    static void shortcutInventory (const juce::File& out)
    {
        line ("PW-WP1 item 21: SHORTCUT INVENTORY (Cmd+K's actions per page, POLAR 1440 x 940)");
        using V = PaulaProcessor::EditorState::View;
        juce::String dump;
        std::map<juce::String, juce::String> seen;   // name -> keys
        for (auto [v, name] : std::vector<std::pair<V, const char*>> { { V::Pattern, "PATTERN" }, { V::Mixer, "MIXER" }, { V::Params, "PARAMS" }, { V::SampleEdit, "SAMPLE EDIT" },
                                                                       { V::Arrange, "ARRANGE" }, { V::Break, "BREAK" }, { V::Table, "TABLE" } })
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed;
            ed.setView (v); ed.refreshAll(); ed.resized(); pump (3);
            int n = 0, keyed = 0;
            for (const auto& it : ed.paletteItems())
            {
                const auto k = it.where + " | " + it.name;
                if (seen.count (k)) continue;
                seen[k] = it.keys;
                dump << name << " | " << it.where << " | " << it.name << " | " << (it.keys.isEmpty() ? juce::String ("-") : it.keys) << "\n";
                ++n; if (it.keys.isNotEmpty()) ++keyed;
            }
            line ("  " + juce::String (name) + ": " + juce::String (n) + " new actions, " + juce::String (keyed) + " with a key");
        }
        out.getChildFile ("shortcut_inventory.txt").replaceWithText (dump);
        check (! seen.empty(), "inventory written: " + juce::String ((int) seen.size()) + " actions (shortcut_inventory.txt)");
    }

    // ---- PW-WP1 / PW-WP2 items 16 + 50 (PF-038, D11): song jumps while the song plays - a click on a position (sequence list or
    // arranger) or a section's name plays it when the block playing ends (the default) or now, by the setting; the position menu
    // leads with both; a second click calls a waiting jump off; ONLY SELECTS and a stopped song keep the click as before
    static void songJumps (const juce::File& out)
    {
        line ("PW-WP2 items 16 + 50 (PF-038, D11): SONG JUMPS - WHEN THIS BLOCK ENDS / NOW (POLAR 1440 x 940)");
        Rig r (22, 1440, 940);
        auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& song = pr.song; auto& sq = ed.sequence; auto& lane = ed.getLane();
        const int savedMode = PaulaEditor::jumpClickMode();
        PaulaEditor::setJumpClickMode (0);
        pr.withLock ([&] {
            while (song.blocks.size() < 4) song.blocks.push_back (prv::Block {});
            for (int b = 0; b < 4; ++b) song.blocks[(size_t) b].lines = 16;
            song.sequence = { 0, 1, 2, 3 };
            song.sections = { { 0, "INTRO" }, { 2, "DROP" } };
            song.tempo = 125; song.speed = 6;
        });
        ed.setLane (true); st.seqPos = 0; ed.refreshAll(); ed.resized(); pump (5);
        auto pos = [&] { return std::make_pair (pr.player.uiSeqPos.load(), pr.player.uiLine.load()); };
        auto listClick = [&] (int row) { auto& l = sq.listView(); const auto o = l.rowOrigin (row); l.onClick (row, mouseAt (l, { o.x + (float) l.getWidth() * 0.6f, o.y + 3.0f })); pump (2); };
        auto startSong = [&] { pr.withLock ([&] { pr.player.playSong (0, 0); }); ed.refreshAll(); };
        constexpr int kLine = 12;   // (480-sample blocks: 5760 samples a line at 125 BPM, speed 6)

        // (1) the default: a click on position 002 in the list while the song plays - it waits for the block's end, then the song goes on there
        startSong(); r.play (kLine * 3);
        const auto lane0 = lane.createComponentSnapshot (lane.getLocalBounds(), true, 1.0f);
        listClick (2);
        const bool cued = pr.player.cuedSongPos() == 2 && ! pr.player.cuedSongNow() && ed.statusText.startsWith ("POSITION 002 (DROP) PLAYS WHEN THIS BLOCK ENDS");
        lane.repaint(); pump (2);
        const auto lane1 = lane.createComponentSnapshot (lane.getLocalBounds(), true, 1.0f);
        snapTo (ed, out, "pw_wp2_item16_jump_waiting_1440.png");
        int ringed = 0; for (int y = 0; y < lane0.getHeight(); y += 2) for (int x = 0; x < lane0.getWidth(); x += 2) if (lane0.getPixelAt (x, y) != lane1.getPixelAt (x, y)) ++ringed;
        r.play (kLine * 12);
        const auto before = pos();
        r.play (kLine);
        const auto after = pos();
        check (cued && before == std::make_pair (0, 15) && after == std::make_pair (2, 0) && pr.player.cuedSongPos() < 0 && ringed > 30,
               "a click on 002 while the song plays: NEXT on the arranger (" + juce::String (ringed) + " px), position 000 plays to its last line (" + juce::String (before.first) + ":"
               + juce::String (before.second) + "), then 002 from its top (" + juce::String (after.first) + ":" + juce::String (after.second) + "); said: " + ed.statusText);
        r.play (kLine * 16);
        check (pos() == std::make_pair (3, 0) && pr.player.getMode() == prv::Player::Mode::Song, "the song goes on from there (003 next)");

        // (2) a second click on the waiting position calls it off; the song carries on as it was
        startSong(); r.play (kLine * 2);
        listClick (3); listClick (3);
        r.play (kLine * 14);
        check (pr.player.cuedSongPos() < 0 && pos() == std::make_pair (1, 0) && ed.statusText.contains ("CALLED OFF"), "clicked again: the jump is called off - 001 follows 000 as always (said: " + ed.statusText + ")");

        // (3) the position menu leads with the jumps while the song plays; JUMP TO THIS POSITION NOW goes at the next line
        startSong(); r.play (kLine * 4);
        const auto top = prv::ui::SeqEditor::sharedTopLines() (3);
        const bool menuTop = top.size() == 2 && top[0].name.startsWith ("PLAY THIS POSITION WHEN THIS BLOCK ENDS") && top[1].name == "JUMP TO THIS POSITION NOW";
        if (menuTop) top[1].action();
        const bool nowCued = pr.player.cuedSongNow() && pr.player.cuedSongPos() == 3;
        r.play (kLine);
        check (menuTop && nowCued && pos() == std::make_pair (3, 0), "the position menu while playing: PLAY ... WHEN THIS BLOCK ENDS and JUMP TO THIS POSITION NOW first; NOW goes at the next line (" + juce::String (pos().first) + ":" + juce::String (pos().second) + ")");

        // (4) a section's name on the arranger: its first position
        startSong(); r.play (kLine * 2);
        const float my = lane.markerRowH() * 0.5f;
        float mx = -1.0f;
        for (float x = 0.0f; x < (float) lane.getWidth(); x += 2.0f) if (lane.markerNameAt (x) == 2) { mx = x + 1.0f; break; }
        if (mx >= 0.0f) lane.mouseDown (mouseAt (lane, { mx, my }));
        pump (2);
        check (mx >= 0.0f && pr.player.cuedSongPos() == 2 && ! pr.player.cuedSongNow(), "a click on DROP's name in the arranger while playing: 002 waits for the block's end (x " + juce::String (mx, 0) + ")");
        listClick (2);   // (called off again)

        // (5) the setting: JUMPS NOW, then ONLY SELECTS (as before: no jump)
        PaulaEditor::setJumpClickMode (1);
        listClick (1);
        const bool nowByClick = pr.player.cuedSongNow() && pr.player.cuedSongPos() == 1;
        r.play (kLine);
        const bool landed = pos().first == 1 && pos().second == 0;
        PaulaEditor::setJumpClickMode (2);
        listClick (3);
        const bool selectsOnly = pr.player.cuedSongPos() < 0;
        check (nowByClick && landed && selectsOnly, "setting JUMPS NOW: a click goes at the next line (" + juce::String ((int) landed) + "); ONLY SELECTS: no jump (" + juce::String ((int) selectsOnly) + ")");
        PaulaEditor::setJumpClickMode (0);
        // LOOP SECTION on: a click picks the part to loop, as it always has - no jump waits
        st.sectionLoop = true;
        listClick (3);
        const bool loopKeepsClick = pr.player.cuedSongPos() < 0;
        st.sectionLoop = false;
        check (loopKeepsClick, "LOOP SECTION on: a click while playing picks the part to loop as before - no song jump waits");
        // the setting's line is on the position menu
        bool settingLine = false;
        for (const auto& m : prv::ui::SeqEditor::sharedMenuLines() (1)) if (m.name.startsWith ("A CLICK WHILE THE SONG PLAYS: PLAYS IT WHEN THIS BLOCK ENDS")) settingLine = true;

        // (6) planted control: stopped, the click selects the position as before and nothing waits; the menu has no jump lines
        pr.withLock ([&] { pr.player.stop(); }); ed.refreshAll(); pump (2);
        listClick (2);
        check (settingLine && pr.player.cuedSongPos() < 0 && st.seqPos == 2 && prv::ui::SeqEditor::sharedTopLines() (2).empty(),
               "control: stopped, a click selects 002 as before (selected " + juce::String (st.seqPos) + "), no jump lines; the click setting is on the menu");
        PaulaEditor::setJumpClickMode (savedMode);
    }

    static void instrumentWorkflow (const juce::File& out)
    {
        line ("CP21. Instrument workflow: item 28 MONO / POLY, item 29 OUT, item 41 SOLO, item 57 REPLACE - KEEP SETTINGS, item 32 note-triggered envelopes");
        // ---- item 28: POLY / MONO on PARAMS (POLAR: the VOL ENVELOPE header's right) - one undo step, the instrument's own
        for (int skin : { 22, 21 })
            for (auto& d : kMacSizes)
            {
                if (d[0] != 1024 && d[0] != 1440) continue;
                if (skin == 21 && d[0] != 1440) continue;
                Rig r (skin, d[0], d[1]);
                auto& ed = *r.ed; auto& pp = ed.params; auto& st = r.proc->editorState;
                st.instrument = 0; ed.refreshAll(); ed.instruments.openParams(); ed.resized(); pump (5);
                const juce::String sz = juce::String (skin == 22 ? "POLAR " : "MUTATOR ") + juce::String (d[0]) + " x " + juce::String (d[1]) + ": ";
                const auto mb = pp.monoBtn.getBounds();
                const bool placed = pp.monoBtn.isVisible() && ! mb.isEmpty() && pp.getLocalBounds().contains (mb)
                                    && (skin != 22 || (pp.envBox.contains (mb.toFloat()) && ! mb.intersects (pp.envOnBtn.getBounds())))
                                    && ! mb.intersects (pp.amigaBtn.getBounds()) && ! mb.intersects (pp.pan.getBounds());
                const bool starts = pp.monoBtn.getButtonText() == "POLY" && ! pp.monoBtn.getToggleState() && ! r.proc->song.instruments[0].mono;
                const int u = r.proc->history.undoCount();
                pp.monoBtn.triggerClick(); settle();
                if (skin == 22 && d[0] == 1440) { ed.refreshAll(); pump (2); snapTo (ed, out, "cp21_item28_mono_params_1440.png"); }
                const bool on = r.proc->song.instruments[0].mono && ! r.proc->song.instruments[1].mono && pp.monoBtn.getButtonText() == "MONO" && pp.monoBtn.getToggleState()
                                && r.proc->history.undoCount() == u + 1 && ed.statusText.contains ("MONO: ONE NOTE AT A TIME");
                r.proc->history.undo(); ed.refreshAll(); pump (2);
                const bool undone = ! r.proc->song.instruments[0].mono && pp.monoBtn.getButtonText() == "POLY";
                check (placed && starts && on && undone, sz + "item 28: POLY / MONO on PARAMS " + (skin == 22 ? "(the VOL ENVELOPE header's right) " : "(beside AMIGA L/R) ")
                       + "- placed, nothing overlapping " + (placed ? "yes" : "NO (" + mb.toString() + ")") + "; POLY to start " + (starts ? "yes" : "NO")
                       + "; MONO: this instrument only, one undo step, said " + (on ? "yes" : "NO") + "; undone " + (undone ? "yes" : "NO"));
                // ---- item 29: OUT beside VOL - in POLAR the VOLUME module's second knob; other skins: the UTILITY row after VOL
                auto& ut = pp.utility;
                const auto ob = ut.out.getBounds() + ut.getPosition();
                const bool outPlaced = ut.out.isVisible() && ! ob.isEmpty() && pp.getLocalBounds().contains (ob)
                                       && (skin != 22 || (pp.panBox.contains (ob.toFloat()) && ut.out.rotary && ut.out.knob))
                                       && ! ut.out.getBounds().intersects (ut.vol.getBounds()) && ! ut.out.getBounds().intersects (ut.width.getBounds()) && ! ut.out.getBounds().intersects (ut.mono.getBounds())
                                       && ! ob.intersects (pp.pan.getBounds());
                // (NEW-066) and what a fused multiply-add gives on Apple's compilers - 0 dB coming back as -0.000002 dB - reads 0.0 too, never "-0.0"
                const bool outStarts = r.proc->song.instruments[0].outDb == 0.0f && ut.out.format (ut.out.value) == "0.0 DB"
                                       && prv::ui::UtilityStrip::outText (-0.000002f) == "0.0 DB" && prv::ui::UtilityStrip::outText (0.000002f) == "0.0 DB"
                                       && juce::String (-0.000002f, 1) == "-0.0";   // (the planted control: the plain formatting is what read "-0.0 DB" on the Mac)
                const int u2 = r.proc->history.undoCount();
                ut.setOut (-6.04f); pump (2);
                if (skin == 22 && d[0] == 1440) snapTo (ed, out, "cp21_item29_out_params_1440.png");
                const bool outSet = r.proc->song.instruments[0].outDb == -6.0f && r.proc->history.undoCount() == u2 + 1 && ed.statusText.contains ("OUT -6.0 DB")
                                    && ed.statusText.contains ("AFTER ITS EQ AND EFFECTS") && ut.out.format (ut.out.value) == "-6.0 DB" && r.proc->song.instruments[0].volume == 40;
                ut.setOut (prv::Instrument::kOutMinDb - 5.0f); pump (2);
                const bool outInf = r.proc->song.instruments[0].outDb == prv::Instrument::kOutMinDb && ut.out.format (ut.out.value) == "-INF";
                r.proc->history.undo(); r.proc->history.undo(); ed.refreshAll(); pump (2);
                const bool outUndone = r.proc->song.instruments[0].outDb == 0.0f;
                check (outPlaced && outStarts && outSet && outInf && outUndone, sz + "item 29: OUT " + (skin == 22 ? "in the VOLUME module beside VOL" : "in the UTILITY row after VOL")
                       + " - placed, nothing overlapping " + (outPlaced ? "yes" : "NO (" + ob.toString() + ")") + "; 0.0 DB to start " + (outStarts ? "yes" : "NO (outDb " + juce::String (r.proc->song.instruments[0].outDb, 6) + ", shown \"" + ut.out.format (ut.out.value) + "\", slider " + juce::String (ut.out.value, 7) + ")")
                       + "; -6.0 DB: one undo step, said, VOL untouched " + (outSet ? "yes" : "NO") + "; the bottom -INF " + (outInf ? "yes" : "NO") + "; undone " + (outUndone ? "yes" : "NO"));
                // ---- (PW.4 C05) the instrument list's level is OUT: the list and PARAMS' OUT in step, VOL untouched, one undo step a change
                {
                    auto& lv = ed.instruments.vol;
                    const int u3 = r.proc->history.undoCount();
                    const int vol0 = r.proc->song.instruments[0].volume;
                    lv.setValue (-35, true); pump (2);
                    ed.refreshAll(); pump (2);
                    const juce::String setState = "outDb " + juce::String (r.proc->song.instruments[0].outDb, 3) + ", VOL " + juce::String (r.proc->song.instruments[0].volume) + " (was " + juce::String (vol0)
                                                + "), undo +" + juce::String (r.proc->history.undoCount() - u3) + " \"" + r.proc->history.nextUndoLabel() + "\", PARAMS \"" + ut.out.format (ut.out.value) + "\", list \"" + lv.format (lv.getValue()) + "\"";
                    const bool listSets = r.proc->song.instruments[0].outDb == -3.5f && r.proc->song.instruments[0].volume == vol0 && r.proc->history.undoCount() == u3 + 1
                                          && r.proc->history.nextUndoLabel() == "INSTRUMENT OUT" && ut.out.format (ut.out.value) == "-3.5 DB" && lv.format (lv.getValue()) == "-3.5";
                    ut.setOut (2.0f); ed.refreshAll(); pump (2);
                    const bool listFollows = lv.getValue() == 20 && lv.format (lv.getValue()) == "+2.0";
                    lv.setValue (-600, true); pump (2);
                    const bool listInf = r.proc->song.instruments[0].outDb == prv::Instrument::kOutMinDb && lv.format (lv.getValue()) == "-INF" && lv.parse ("-INF") == -600 && lv.parse ("-6.3") == -63;
                    const juce::String infState = "outDb " + juce::String (r.proc->song.instruments[0].outDb, 3) + ", list \"" + lv.format (lv.getValue()) + "\", parse -INF " + juce::String (lv.parse ("-INF")) + ", -6.3 " + juce::String (lv.parse ("-6.3"));
                    while (r.proc->history.undoCount() > u3) r.proc->history.undo();
                    ed.refreshAll(); pump (2);
                    const bool listUndone = r.proc->song.instruments[0].outDb == 0.0f && r.proc->song.instruments[0].volume == vol0 && lv.getValue() == 0;
                    check (listSets && listFollows && listInf && listUndone, sz + "PW.4 C05: the instrument list's level is OUT - sets OUT (-3.5 DB), VOL untouched, one undo step " + juce::String (listSets ? "yes" : "NO (" + setState + ")")
                           + "; follows PARAMS' OUT " + (listFollows ? "yes" : "NO") + "; -INF and typed dB " + (listInf ? "yes" : "NO (" + infState + ")") + "; undone " + (listUndone ? "yes" : "NO"));
                }
                // ---- item 41: SOLO by instrument - POLAR: its key beside LOOP; every skin: MORE's SOLO line. Not an edit (no undo step)
                auto& ip = ed.instruments;
                auto& pr = *r.proc;
                ed.setView (PaulaProcessor::EditorState::View::Pattern); ed.resized(); pump (3);
                const auto sb = ip.soloBtn.getBounds(), lb = ip.loopBtn.getBounds(), mb2 = ip.moreBtn.getBounds();
                bool keyOk = true;
                if (skin == 22)
                {
                    bool clear = true;
                    for (auto* c : ip.getChildren()) if (c != &ip.soloBtn && c->isVisible() && c->getBounds().intersects (sb)) clear = false;
                    keyOk = ip.soloBtn.isVisible() && ip.getLocalBounds().contains (sb) && sb.getX() >= lb.getRight() && sb.getRight() <= mb2.getX()
                            && sb.getY() == lb.getY() && sb.getWidth() == lb.getWidth() && clear && ip.soloBtn.getButtonText() == "SOLO";
                }
                else keyOk = ! ip.soloBtn.isVisible();
                juce::StringArray more; for (auto& [n, f] : ip.moreItems()) more.add (n);
                const bool inMore = more.contains ("SOLO (THIS INSTRUMENT ALONE)");
                // the mixer's own choices: track 3 SOLO, track 2 MUTE - track 1 silent, track 2 muted
                pr.muteSolo.trackSolo[2] = true; pr.muteSolo.trackMute[1] = true; pr.applyMuteSolo();
                const bool mixerBefore = pr.player.mute[0].load() && pr.player.mute[1].load() && ! pr.player.mute[2].load();
                const int u3 = pr.history.undoCount();
                st.instrument = 0; ed.refreshAll(); pump (2);
                if (skin == 22) ip.soloBtn.triggerClick(); else { for (auto& [n, f] : ip.moreItems()) if (n == "SOLO (THIS INSTRUMENT ALONE)") f(); }
                settle(); ed.refreshAll(); pump (2);
                if (skin == 22) snapTo (ed, out, "cp21_item41_solo_" + juce::String (d[0]) + ".png");
                const bool soloOn = pr.player.instSolo.load() == 1u && pr.history.undoCount() == u3 && ed.statusText.contains ("SOLO 01 - ONLY IT, WHEREVER IT PLAYS")
                                    && ip.list.getRowText (0).contains ("SOLO") && ! ip.list.getRowText (1).contains ("SOLO") && ip.list.isRowDim (1) && ! ip.list.isRowDim (0)
                                    && (skin != 22 || ip.soloBtn.getToggleState());
                // while an instrument is soloed, its SOLO is the one in force: the mixer's track SOLO waits, a track's own MUTE still wins
                const bool mixerDuring = ! pr.player.mute[0].load() && pr.player.mute[1].load() && ! pr.player.mute[2].load() && pr.muteSolo.trackSolo[2];
                // CMD / CTRL adds another; a plain click on the soloed one alone takes SOLO off; the mixer's SOLO back as it was
                pr.toggleInstrumentSolo (1, true);
                const bool added = pr.player.instSolo.load() == 3u;
                pr.toggleInstrumentSolo (1, true); ed.refreshAll(); pump (1);
                if (skin == 22) ip.soloBtn.triggerClick(); else ip.soloInstrument (0, false);
                settle(); ed.refreshAll(); pump (2);
                const bool soloOff = pr.player.instSolo.load() == 0u && ed.statusText.contains ("SOLO OFF") && ! ip.list.isRowDim (1) && ! ip.list.getRowText (0).contains ("SOLO")
                                     && (skin != 22 || ! ip.soloBtn.getToggleState());
                const bool mixerAfter = pr.player.mute[0].load() && pr.player.mute[1].load() && ! pr.player.mute[2].load();
                // another song loaded: no SOLO carried over to its instruments
                pr.toggleInstrumentSolo (3, false);
                auto other = std::make_unique<prv::Song>();
                pr.replaceSong (std::move (*other)); ed.refreshAll(); pump (3);
                const bool cleared = pr.player.instSolo.load() == 0u;
                pr.muteSolo.trackSolo[2] = false; pr.muteSolo.trackMute[1] = false; pr.applyMuteSolo();
                check (keyOk && inMore && mixerBefore && soloOn && mixerDuring && added && soloOff && mixerAfter && cleared,
                       sz + "item 41: SOLO " + (skin == 22 ? "beside LOOP (same size, before MORE, nothing over it)" : "in MORE (no key)") + " " + (keyOk ? "yes" : "NO (" + sb.toString() + ")")
                       + ", MORE's line " + (inMore ? "yes" : "NO") + "; on: instrument 01 alone, said, its row marked, the others dimmed, no undo step " + (soloOn ? "yes" : "NO")
                       + "; the mixer's track SOLO waits, a track MUTE still wins " + (mixerBefore && mixerDuring ? "yes" : "NO") + "; CMD adds " + (added ? "yes" : "NO")
                       + "; off again, the mixer's SOLO back " + (soloOff && mixerAfter ? "yes" : "NO") + "; another song loaded - none carried over " + (cleared ? "yes" : "NO"));
            }
        // ---- item 32: note-triggered envelopes - a new ENV on an instrument's insert starts on AUTO (that instrument's notes, any track, the
        // keys); WHOSE NOTES TRIGGER IT? offers AUTO there (not on a track's insert); each change one undo step; the key says which.
        // (M-5: made from the TB6 section's right-click - the earlier layout. Under the V4 default an instrument's own ENV 1-4 follow its notes,
        // and a song ENV's WHOSE NOTES is reached through SONG MODULATORS' ALL SETTINGS)
        {
            const juce::ScopedValueSetter<bool> earlierLayout (prv::ui::modV4Default(), false);
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState; auto& mx = ed.getMixer(); auto& song = pr.song;
            const int slot = prv::instrumentSlot (0, 0);
            pr.withLock ([&] { prv::initFxSlot (song.mixer.slot (slot), prv::FxType::Filter); });
            pr.updateMixerEffects();
            st.instrument = 0; ed.refreshAll();
            ed.getInstruments().openEqFx(); pump (5);
            mx.openEffect (slot); pump (5);
            auto& dp = mx.deviceModPanel();
            const auto targets = prv::deviceTargets (prv::FxType::Filter);
            dp.selectTab (prv::DeviceTab::Env1); pump (2);
            const int u0 = pr.history.undoCount();
            const bool added = dp.addModulator (targets[0]); pump (2);
            const int m = dp.modulator();
            const bool autoDefault = added && m >= 0 && song.mixer.mods.mod[m].x.notesInstr == 0 && pr.history.undoCount() == u0 + 1 && dp.keyNames().contains ("AUTO: 01");
            snapTo (ed, out, "cp21_item32_auto_env_1440.png");
            auto items = dp.notesMenuItems();
            const bool menuAuto = ! items.empty() && items[0].name.startsWith ("AUTO: INSTRUMENT 01'S NOTES");
            auto pick = [&] (const juce::String& n) { for (auto& it : dp.notesMenuItems()) if (it.name == n) { it.action(); pump (2); return true; } return false; };
            const int u1 = pr.history.undoCount();
            const bool toTrack = pick ("NOTES FROM TRACK 1") && song.mixer.mods.mod[m].x.notesInstr == -1 && prv::modNotesFrom (song.mixer.mods.mod[m]) == 0
                                 && pr.history.undoCount() == u1 + 1 && dp.keyNames().contains ("TRACK 1");
            const bool toAuto = items[0].action != nullptr && (items[0].action(), pump (2), song.mixer.mods.mod[m].x.notesInstr == 0) && pr.history.undoCount() == u1 + 2
                                && ed.statusText.contains ("AUTO: INSTRUMENT 01'S NOTES TRIGGER IT");
            pr.history.undo(); ed.refreshAll(); pump (2);
            const bool undone = song.mixer.mods.mod[m].x.notesInstr == -1 && prv::modNotesFrom (song.mixer.mods.mod[m]) == 0;
            // a track's insert: no AUTO (its notes are the track's), a new ENV follows that track as before
            const int tslot = prv::trackSlot (0, 0);
            pr.withLock ([&] { prv::initFxSlot (song.mixer.slot (tslot), prv::FxType::Filter); });
            pr.updateMixerEffects();
            mx.openEffect (tslot); pump (5);
            dp.selectTab (prv::DeviceTab::Env1); pump (2);
            const bool tAdded = dp.addModulator (targets[0]); pump (2);
            const int tm = dp.modulator();
            bool tNoAuto = tAdded && tm >= 0 && song.mixer.mods.mod[tm].x.notesInstr == -1 && prv::modNotesFrom (song.mixer.mods.mod[tm]) == 0;
            for (auto& it : dp.notesMenuItems()) if (it.name.startsWith ("AUTO")) tNoAuto = false;
            check (autoDefault && menuAuto && toTrack && toAuto && undone && tNoAuto,
                   "POLAR 1440 x 940: item 32: a new ENV on instrument 01's FILTER starts on AUTO, one undo step, its key says AUTO: 01 " + juce::String (autoDefault ? "yes" : "NO")
                   + "; WHOSE NOTES TRIGGER IT? offers AUTO first " + (menuAuto ? "yes" : "NO") + "; TRACK 1 picked (AUTO off, NOTES FROM TRACK 1, one step) " + (toTrack ? "yes" : "NO")
                   + "; AUTO again, said " + (toAuto ? "yes" : "NO") + "; undone " + (undone ? "yes" : "NO") + "; a track's insert: no AUTO, follows its track as before " + (tNoAuto ? "yes" : "NO"));
        }
        // ---- item 57: REPLACE - KEEP SETTINGS - the right-click / MORE line, the editor's choices (a built-in synth), one undo step that
        // redo repeats; with automation on the old source's own controls, the whole song's step (the lanes come back unbypassed)
        for (int skin : { 22, 21 })
        {
            Rig r (skin, 1440, 940);
            auto& ed = *r.ed; auto& pr = *r.proc; auto& st = pr.editorState;
            const juce::String sz = juce::String (skin == 22 ? "POLAR" : "MUTATOR") + " 1440 x 940: ";
            auto& a = pr.song.instruments[0];
            const bool startsSample = a.hasData() && ! a.isPlugin();
            pr.withLock ([&] { a.volume = 33; a.outDb = -3.0f; a.mono = true; a.volEnv.on = true; });
            const auto name0 = a.name;
            st.instrument = 0; ed.refreshAll(); pump (2);
            juce::StringArray more; for (auto& [n, f] : ed.instruments.moreItems()) more.add (n);
            const bool inMore = more.contains ("REPLACE - KEEP SETTINGS...") && ed.instruments.openReplaceKeep != nullptr;
            const int u = pr.history.undoCount();
            ed.replaceKeepSettings (0); pump (2);
            const bool asked = ed.choice.isVisible();
            if (skin == 22) snapTo (ed, out, "cp21_item57_replace_with_1440.png");
            ed.choice.choose (1); pump (2);
            const bool askedWhich = ed.choice.isVisible();
            ed.choice.choose (10); pump (3);   // (TG 101)
            auto& b = pr.song.instruments[0];
            const bool replaced = b.isPlugin() && b.pluginKey == prv::kTg101Key && b.volume == 33 && b.outDb == -3.0f && b.mono && b.volEnv.on && pr.history.undoCount() == u + 1
                                  && ed.statusText.contains ("REPLACED BY THE TG 101 - SETTINGS KEPT") && pr.pluginLoadedInstrument (0);
            const juce::String why57 = "plug-in " + juce::String ((int) b.isPlugin()) + " key " + juce::String (b.pluginKey) + " vol " + juce::String (b.volume) + " out " + juce::String (b.outDb)
                                     + " mono " + juce::String ((int) b.mono) + " env " + juce::String ((int) b.volEnv.on) + " steps +" + juce::String (pr.history.undoCount() - u)
                                     + " synth " + juce::String ((int) pr.pluginLoadedInstrument (0)) + " said: " + ed.statusText;
            if (skin == 22) snapTo (ed, out, "cp21_item57_replaced_tg101_1440.png");
            pr.history.undo(); ed.refreshAll(); pump (3);
            const bool undone = ! pr.song.instruments[0].isPlugin() && pr.song.instruments[0].name == name0 && pr.song.instruments[0].volume == 33 && ! pr.pluginLoadedInstrument (0);
            pr.history.redo(); ed.refreshAll(); pump (3);
            const bool redone = pr.song.instruments[0].pluginKey == prv::kTg101Key && pr.song.instruments[0].outDb == -3.0f;
            // a lane on the TG 101's own parameter 4, and a sample in its place: the lane bypassed; undo (the whole song's step) brings it back
            pr.withLock ([&] { prv::AutoLane l; l.target = prv::kAutoInstrumentBase + 0; l.param = 4; l.name = "TG 101: P4"; l.points = { prv::AutoPoint { 0.0f, 0.3f, 0.0f } }; pr.song.blocks[0].lanes.push_back (l); });
            const size_t ln = pr.song.blocks[0].lanes.size() - 1;
            prv::Instrument smp; smp.name = "BACK TO A SAMPLE"; smp.data.assign (2000, 300);
            juce::String said;
            const int u2 = pr.history.undoCount();
            const bool ok2 = pr.replaceKeepingSettings (0, smp, said);
            const bool bypassed = ok2 && pr.song.blocks[0].lanes[ln].bypass && ! pr.song.instruments[0].isPlugin() && pr.song.instruments[0].volume == 33 && pr.history.undoCount() == u2 + 1
                                  && said.contains ("1 AUTOMATION LANE ON ITS CONTROLS (BYPASSED");
            pr.history.undo(); ed.refreshAll(); pump (3);
            const bool lanesBack = ln < pr.song.blocks[0].lanes.size() && ! pr.song.blocks[0].lanes[ln].bypass && pr.song.instruments[0].pluginKey == prv::kTg101Key;
            // refused: an empty instrument - said, nothing changed, no undo step
            const int u3 = pr.history.undoCount();
            ed.replaceKeepSettings (40); pump (2);
            const bool emptyRefused = ! ed.choice.isVisible() && ed.statusText.contains ("IS EMPTY - NO SETTINGS TO KEEP") && pr.history.undoCount() == u3;
            check (startsSample && inMore && asked && askedWhich && replaced && undone && redone && bypassed && lanesBack && emptyRefused,
                   sz + "item 57: REPLACE - KEEP SETTINGS in MORE (and the right-click) " + (inMore ? "yes" : "NO") + "; asked what with, then which synth " + (asked && askedWhich ? "yes" : "NO")
                   + "; the sample replaced by the TG 101, VOL / OUT / MONO / AMP ENV kept, one undo step, said, the synth made " + (replaced ? juce::String ("yes") : "NO (" + why57 + ")")
                   + "; undo " + (undone ? "yes" : "NO") + ", redo " + (redone ? "yes" : "NO") + "; a lane on the synth's own control bypassed when a sample replaces it, said " + (bypassed ? "yes" : "NO")
                   + ", undone with the whole song's step " + (lanesBack ? "yes" : "NO") + "; an empty instrument refused, said, no step " + (emptyRefused ? "yes" : "NO"));
        }
    }

    static void productionWorkflow (const juce::File& out)
    {
        line ("PW. Production Workflow Programme: item 2 (NEW-055), item 3 (PG-024 extended), item 4 (PG-029), items 31 / 52 (PG-037), item 17 (PB-011), item 38 (PB-010), item 18 (PG-032), item 55 (NEW-056, measured), items 44 / 53 / 56, item 20, item 43, items 22 + 54, items 46 / 35 / 30 / 11, items 5 + 36, item 14, item 37, item 51, D16 DIAGNOSTIC, CP7 review s2A / s2B, CP7 review decision 1 (effect ids), decision 4 (GROUPS)");
        using V = PaulaProcessor::EditorState::View;
        // (the editor's timer does the page keys on every other call - 30 a second - so each check calls it twice)
        // item 2 / NEW-055: the owner's sequence - the instrument's FX page with a MORPH FILTER, then its EQ page
        for (auto& d : kMacSizes)
        {
            if (d[0] != 1024 && d[0] != 1440) continue;
            Rig r (22, d[0], d[1]);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            const juce::String sz = juce::String (d[0]) + " x " + juce::String (d[1]) + ": ";
            const int slot = prv::instrumentSlot (0, 0);
            r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (slot), prv::FxType::Morph); });
            r.proc->updateMixerEffects();
            r.proc->editorState.instrument = 0; ed.refreshAll();
            ed.instruments.fxOnlyBtn.onClick(); pump (5);
            mx.openEffect (slot); pump (5);
            auto* sel = mx.lfoShapeSelector();
            check (sel != nullptr && sel->isVisible(), sz + "item 2: the MORPH FILTER's FX page shows its LFO SHAPE selector (MF-001 kept)");
            ed.instruments.eqOnlyBtn.onClick(); pump (5); ed.timerCallback(); ed.timerCallback(); pump (2);
            check (mx.eqView() && sel != nullptr && ! sel->isVisible(),
                   sz + "item 2 / NEW-055: then the EQ page - the LFO SHAPE selector is not on it (eqView " + juce::String ((int) mx.eqView())
                   + ", selector " + (sel != nullptr ? juce::String ((int) sel->isVisible()) + " " + sel->getBounds().toString() : juce::String ("none")) + ")");
            if (d[0] == 1440) snapTo (ed, out, "pw_item02_eq_after_morph.png");
            ed.instruments.fxOnlyBtn.onClick(); pump (5);
            mx.openEffect (slot); pump (5);
            check (sel != nullptr && sel->isVisible() && ! sel->getBounds().isEmpty(), sz + "item 2: back on the MORPH FILTER's FX page the selector is shown again");
            ed.setView (V::Pattern); pump (2);
        }
        // item 3: LOAD / EDIT / PARAMS lit like EQ / FX while their page is up (POLAR); one key at most; MUTATOR unchanged
        for (int skin : { 22, 21 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& ins = ed.instruments;
            r.proc->editorState.instrument = 0; ed.refreshAll();
            const bool polar = skin == 22;
            const juce::String sk = polar ? "POLAR: " : "MUTATOR: ";
            auto lit = [&]
            {
                juce::String t;
                for (auto* b : { &ins.loadBtn, &ins.editBtn, &ins.paramsBtn, &ins.eqOnlyBtn, &ins.fxOnlyBtn }) t << (b->getToggleState() ? "1" : "0");
                return t;
            };
            const std::pair<prv::ui::PixButton*, juce::String> keys[] = { { &ins.loadBtn, "10000" }, { &ins.editBtn, "01000" }, { &ins.paramsBtn, "00100" } };
            for (auto& k : keys)
            {
                ed.setView (V::Pattern); pump (2); ed.timerCallback(); ed.timerCallback();
                k.first->onClick(); pump (5); ed.timerCallback(); ed.timerCallback(); pump (2);
                const juce::String want = polar ? k.second : juce::String ("00000");
                check (lit() == want, sk + "item 3: " + k.first->getButtonText() + " pressed (view " + juce::String ((int) r.proc->editorState.view)
                       + "): lit keys LOAD EDIT PARAMS EQ FX = " + lit() + ", expected " + want);
            }
            ed.setView (V::Pattern); pump (2); ed.timerCallback(); ed.timerCallback();
            check (lit() == "00000", sk + "item 3: back on the pattern no instrument key is lit (" + lit() + ", view " + juce::String ((int) r.proc->editorState.view)
                   + ", page key " + juce::String (ed.pageKey) + " for view " + juce::String ((int) ed.pageKeyView) + ")");
        }
        // items 31 / 52 (PG-037, D13): AUTO INST - off by default; off: a click on the note leaves the instrument, a click on its
        // number picks it; on: a click on the note picks it (FOLLOW INSTRUMENT as before); the POLAR key, hidden in MUTATOR
        for (int skin : { 22, 21 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& pe = ed.pattern; auto& st = r.proc->editorState;
            const juce::String sk = skin == 22 ? "POLAR: " : "MUTATOR: ";
            prv::prefs().removeValue ("autoInst");   // (a user who never chose: D13's default)
            check (! prv::ui::PatternEditor::followInstrument(), sk + "items 31 / 52: AUTO INST is off by default");
            st.view = V::Pattern; ed.setView (V::Pattern); ed.refreshAll(); ed.resized(); pump (3);
            check (skin == 22 ? (ed.autoInstBtn.isVisible() && ! ed.autoInstBtn.getToggleState() && ! ed.autoInstBtn.getBounds().isEmpty()
                                 && ed.autoInstBtn.getX() > ed.noteOffsBtn.getRight() && ed.autoInstBtn.getBounds().getCentreY() == ed.noteOffsBtn.getBounds().getCentreY())
                              : ! ed.autoInstBtn.isVisible(),
                   sk + (skin == 22 ? "the AUTO INST key beside NOTE-OFFS, unlit " : "no AUTO INST key (the CAPTURE / View menus have it) ") + ed.autoInstBtn.getBounds().toString());
            // a note with instrument 03 on track 1, line 2; the list on instrument 01
            r.proc->withLock ([&] { auto& b = r.proc->song.blocks[(size_t) r.proc->song.safeBlock (st.block)]; b.at (2, 0) = prv::Cell { 25, 3, 0, 0 }; });
            st.instrument = 0; st.track = 0; ed.refreshAll(); pump (2);
            auto pointFor = [&] (int line, int track, int column) -> juce::Point<float>
            {
                for (float y = 0; y < (float) pe.getHeight(); y += 1.0f)
                    for (float x = 0; x < (float) pe.getWidth(); x += 2.0f)
                    {
                        int l = 0, t = 0, c = 0;
                        if (pe.cellAt ({ x, y }, l, t, c) && l == line && t == track && c == column) return { x + 1.0f, y };
                    }
                return { -1.0f, -1.0f };
            };
            pe.updateView (false);
            const auto onNote = pointFor (2, 0, 0), onNumber = pointFor (2, 0, 2);
            const bool found = onNote.x >= 0 && onNumber.x >= 0;
            if (found) { pe.mouseDown (mouseAt (pe, onNote)); pe.mouseUp (mouseAt (pe, onNote)); pump (2); }
            check (found && st.instrument == 0, sk + "AUTO INST off: a click on C-3 keeps instrument 01 (now " + juce::String (st.instrument + 1) + ")");
            if (found) { pe.mouseDown (mouseAt (pe, onNumber)); pe.mouseUp (mouseAt (pe, onNumber)); pump (2); }
            check (found && st.instrument == 2, sk + "AUTO INST off: a click on its 03 picks instrument 03 (now " + juce::String (st.instrument + 1) + ")");
            st.instrument = 0; ed.refreshAll(); pump (2);
            if (skin == 22) { ed.autoInstBtn.setToggleState (true, juce::dontSendNotification); ed.autoInstBtn.onClick(); }
            else ed.setFollowInstrument (true);
            pump (2);
            check (prv::ui::PatternEditor::followInstrument() && ed.autoInstBtn.getToggleState(), sk + "AUTO INST turned on (the setting and the key)");
            pe.updateView (false);
            if (found) { pe.mouseDown (mouseAt (pe, onNote)); pe.mouseUp (mouseAt (pe, onNote)); pump (2); }
            check (found && st.instrument == 2, sk + "AUTO INST on: a click on C-3 picks its instrument 03 (now " + juce::String (st.instrument + 1) + ")");
            ed.setFollowInstrument (false);
            prv::prefs().removeValue ("autoInst");
        }
        // item 17 (PB-011): a sample loaded over a sample instrument keeps its settings; the old sample's START / END, loop and slices
        // are cleared and named; one UNDO brings everything back; an empty slot still gets a new instrument
        {
            Rig r (22);
            auto& ed = *r.ed; auto& st = r.proc->editorState;
            // a WAV to load: 30 000 samples of a 220 Hz sine, mono, 44.1 kHz (a length unlike the rig's sample)
            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_pw17");
            dir.deleteRecursively(); dir.createDirectory();
            const auto wav = dir.getChildFile ("NEW_SAMPLE.wav");
            {
                juce::WavAudioFormat fmt;
                std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (wav), 44100.0, 1, 16, {}, 0));
                juce::AudioBuffer<float> b (1, 30000);
                for (int i = 0; i < 30000; ++i) b.setSample (0, i, 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * 220.0 * i / 44100.0));
                if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, 30000);
            }
            // instrument 01 (the rig's sample) with the owner's kind of settings, and things of the old sample
            r.proc->withLock ([&]
            {
                auto& a = r.proc->song.instruments[0];
                a.volEnv.on = true; a.volEnv.attack = 0.02f; a.amigaPan = false; a.pan = 90; a.filter = prv::FilterType::LowPass; a.cutoff = 1800.0f;
                a.volume = 20; a.transpose = 3; a.finetune = -2; a.cents = 11; a.table.on = true; a.table.rows[0].note = 12;
                a.eq.band[0] = { true, true, prv::EqType::Bell, 300.0f, -4.0f, 1.0f }; a.utilWidth = 1.4f; a.sliceKeys = true;
                a.playStart = 100; a.playEnd = 30000; a.loopStart = 200; a.loopLength = 4000; a.slices = { 0, 5000, 10000 };
            });
            const auto before = r.proc->song.instruments[0];
            st.instrument = 0; ed.refreshAll();
            auto& br = ed.browser;
            br.setDirectory (dir); pump (5);
            int at = -1;
            for (int i = 0; i < (int) br.entries.size(); ++i) if (br.entries[(size_t) i].file == wav) at = i;
            br.selected = std::max (0, at);
            const bool loaded = at >= 0 && br.loadSelected();
            pump (2);
            answerLoad (ed, 0);   // (PW.4 C06: KEEP SETTINGS & LOAD - item 17's rule)
            const auto& a = r.proc->song.instruments[0];
            const bool kept = a.volEnv.on && std::abs (a.volEnv.attack - 0.02f) < 1e-6f && ! a.amigaPan && a.pan == 90 && a.filter == prv::FilterType::LowPass
                              && a.cutoff == 1800.0f && a.volume == 20 && a.transpose == 3 && a.finetune == -2 && a.cents == 11 && a.table.on
                              && a.table.rows[0].note == 12 && a.eq.band[0].used && a.eq.band[0].gain == -4.0f && a.utilWidth == 1.4f && a.sliceKeys;
            check (loaded && kept, "item 17: a sample loaded over instrument 01 keeps AMP ENV on, AMIGA L/R off and its pan, the filter, volume, tuning, TABLE, EQ, UTILITY, slice keys"
                   + juce::String (loaded ? "" : " (not loaded: entry " + juce::String (at) + ")"));
            check (loaded && (int) a.data.size() != (int) before.data.size() && a.data != before.data && a.name == "NEW_SAMPLE" && a.playStart == 0 && a.playEnd == 0
                   && ! a.isLooped() && a.slices.empty(),
                   "item 17: the sample itself is the new one (" + juce::String ((int) a.data.size()) + " samples, " + juce::String (a.name) + "); START / END, loop, slices cleared");
            r.proc->history.undo(); pump (2);
            const auto& u = r.proc->song.instruments[0];
            check (u.data == before.data && u.slices == before.slices && u.loopStart == 200 && u.loopLength == 4000 && u.playStart == 100 && u.name == before.name,
                   "item 17: one UNDO brings back the old sample, its START / END, loop and 3 slices");
            // the engine function itself: what it says was cleared; an empty slot gets the new instrument whole
            prv::Instrument t = before, in2;
            in2.data.assign (1000, 1); in2.name = "X"; in2.rate = 22050.0; in2.natRate = 22050.0;
            const auto said = prv::sampleLoadClears (t);
            prv::loadSampleInto (t, in2);
            check (said == "START / END, LOOP, 3 SLICES" && in2.data == before.data && in2.slices == before.slices,
                   "item 17: loadSampleInto names what it cleared (" + juce::String (said) + ") and hands the old sample back for freeing after the lock");
            prv::Instrument empty, in3;
            empty.volEnv.on = true;   // (an empty slot: no sample)
            in3.data.assign (500, 2); in3.name = "Y";
            const auto said3 = prv::sampleLoadClears (empty);
            prv::loadSampleInto (empty, in3);
            check (said3.empty() && empty.name == "Y" && ! empty.volEnv.on && empty.amigaPan, "item 17: an empty slot gets a new instrument (its defaults), as before");
            dir.deleteRecursively();
        }
        // item 17, the review's verification list (PW CP1 review s3): MIDI / modulation assignments, the new file's loop, the stretch
        // made again, UNDO of the whole instrument, mono <-> stereo, a load while the song plays
        {
            Rig r (22);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& br = ed.browser;
            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_pw17b");
            dir.deleteRecursively(); dir.createDirectory();
            auto writeWav = [&] (const juce::String& name, int len, int chans, bool loop)
            {
                const auto f = dir.getChildFile (name);
                juce::StringPairArray meta;
                if (loop) { meta.set ("MidiUnityNote", "60"); meta.set ("NumSampleLoops", "1"); meta.set ("Loop0Type", "0"); meta.set ("Loop0Start", "1000"); meta.set ("Loop0End", "20999"); }
                juce::WavAudioFormat fmt;
                std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (f), 44100.0, (unsigned) chans, 16, meta, 0));
                juce::AudioBuffer<float> b (chans, len);
                for (int c = 0; c < chans; ++c) for (int i = 0; i < len; ++i) b.setSample (c, i, 0.4f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * (110.0 * (c + 1)) * i / 44100.0));
                if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, len);
                return f;
            };
            const auto looped = writeWav ("LOOPED.wav", 30000, 1, true), stereo = writeWav ("STEREO.wav", 26000, 2, false), mono = writeWav ("MONO.wav", 24000, 1, false);
            auto load = [&] (const juce::File& f)
            {
                br.setDirectory (dir); pump (3);
                int at = -1;
                for (int i = 0; i < (int) br.entries.size(); ++i) if (br.entries[(size_t) i].file == f) at = i;
                if (at < 0) return false;
                br.selected = at;
                const bool ok = br.loadSelected();
                answerLoad (ed, 0);   // (PW.4 C06: KEEP SETTINGS & LOAD - item 17's rule)
                return ok;
            };
            st.instrument = 0; ed.refreshAll();
            r.proc->withLock ([&]
            {
                auto& a = r.proc->song.instruments[0];
                a.knobs[0].target = prv::kAutoInstrumentBase + 0; a.knobs[0].param = 1; a.knobs[0].name = "TEST KNOB";
                a.midiCC[0] = 21; a.loopStart = 200; a.loopLength = 4000;
                auto& m = r.proc->song.mixer.mods.mod[0];
                prv::initModulator (m, prv::ModSource::Lfo);
                m.route[0].target = prv::instrumentSlot (0, 0); m.route[0].param = 1; m.route[0].amount = 0.3f;
                prv::initFxSlot (r.proc->song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::Filter);
            });
            r.proc->updateMixerEffects();
            const bool l1 = load (looped);
            const auto& a = r.proc->song.instruments[0];
            const auto& m = r.proc->song.mixer.mods.mod[0];
            check (l1 && a.knobs[0].target == prv::kAutoInstrumentBase && a.knobs[0].param == 1 && a.midiCC[0] == 21 && m.route[0].target == prv::instrumentSlot (0, 0)
                   && m.route[0].amount == 0.3f && r.proc->song.mixer.slot (prv::instrumentSlot (0, 0)).type == prv::FxType::Filter,
                   "item 17: the instrument's knob (MIDI / automation) assignment, its CCs, a modulation route to its insert and the insert itself kept");
            check (l1 && a.loopStart == 1000 && a.loopLength == 20000, "item 17: the new file's own loop (smpl chunk 1000-20999) taken: loop " + juce::String (a.loopStart) + " + " + juce::String (a.loopLength));
            // stretch: a stretched instrument keeps its STRETCH settings; the render is made again from the new sample
            r.proc->withLock ([&] { auto& x = r.proc->song.instruments[0]; x.syncLines = 32; x.stretchMode = 1; });
            for (int k = 0; k < 4; ++k) r.proc->refreshStretches();
            const bool stretched = ! a.stretchSrc.empty() && a.stretchSrc.data.size() == 30000;
            const bool l2 = load (stereo);
            const bool cleared = a.stretchSrc.empty() && a.syncLines == 32 && a.stretchMode == 1;
            for (int k = 0; k < 4; ++k) r.proc->refreshStretches();
            check (stretched && l2 && cleared && ! a.stretchSrc.empty() && a.stretchSrc.data.size() == 26000 && a.stretchSrc.dataR.size() == 26000,
                   "item 17: STRETCH kept (32 lines, CLASSIC); the old render dropped on load and made again from the new (stereo) sample (source " + juce::String ((int) a.stretchSrc.data.size()) + ")");
            r.proc->withLock ([&] { auto& x = r.proc->song.instruments[0]; x.syncLines = 0; x.stretchMode = 0; });
            for (int k = 0; k < 4; ++k) r.proc->refreshStretches();
            check (a.isStereo() && a.data.size() == 26000, "item 17: mono -> stereo: the instrument is stereo, both channels " + juce::String ((int) a.data.size()));
            const auto beforeMono = r.proc->song.instruments[0];
            const bool l3 = load (mono);
            check (l3 && ! a.isStereo() && a.dataR.empty() && a.data.size() == 24000, "item 17: stereo -> mono: the right channel gone, " + juce::String ((int) a.data.size()) + " samples");
            r.proc->history.undo(); pump (2);
            const auto& u = r.proc->song.instruments[0];
            check (u.data == beforeMono.data && u.dataR == beforeMono.dataR && u.name == beforeMono.name && u.loopStart == beforeMono.loopStart && u.loopLength == beforeMono.loopLength
                   && u.playStart == beforeMono.playStart && u.slices == beforeMono.slices && u.volEnv == beforeMono.volEnv && u.knobs[0].target == beforeMono.knobs[0].target
                   && u.midiCC[0] == beforeMono.midiCC[0] && u.rate == beforeMono.rate && u.natRate == beforeMono.natRate && u.volume == beforeMono.volume,
                   "item 17: UNDO gives back the whole instrument as it was before the load (stereo data, name, loop, rate, settings)");
            // a load while the song plays the instrument: playing on, the output finite, no crash (ASan / TSan runs check the memory)
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            bool finite = true;
            for (int k = 0; k < 40; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }
            const bool l4 = load (looped);
            for (int k = 0; k < 80; ++k)
            {
                buf.clear(); r.proc->processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 480; ++i) finite &= std::isfinite (buf.getSample (c, i));
            }
            check (l4 && finite && r.proc->player.isPlaying(), "item 17: loading a sample while the song plays it: playback goes on, the output finite");
            r.proc->withLock ([&] { r.proc->player.stop(); r.proc->song.mixer.mods.mod[0] = prv::Modulator {}; });
            dir.deleteRecursively();
        }
        // item 55 (NEW-056): MEASUREMENT, not a correction - where the display's playing line is against the sound, with and without a
        // master insert that reports 3765 samples of latency (78.4 ms at 48 kHz, as the owner's FASTERMASTER), and a key's sound
        {
            using namespace prv_test;
            Rig r (22);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            addTestPlugins (r.proc->pluginHost, { { "PW LATENCY FX", false, 480, 220, false, juce::Colour (0xff304050), 3765 } });
            r.proc->withLock ([&]
            {
                auto& sg = r.proc->song;
                auto& a = sg.instruments[0];
                a = prv::Instrument {}; a.name = "CLICK"; a.data.assign (24000, 0);
                for (int i = 0; i < 200; ++i) a.data[(size_t) i] = 20000;
                a.rate = 48000.0; a.natRate = 48000.0; a.volume = 64;
                for (auto& bl : sg.blocks) bl.clear();
                sg.blocks[0].at (16, 0).note = 25; sg.blocks[0].at (16, 0).instr = 1;
                sg.tempo = 125; sg.speed = 6; sg.sequence = { 0 };
            });
            r.proc->updateMixerEffects();
            const int B = 32;   // (block size: the measurement's resolution, 0.67 ms)
            juce::AudioBuffer<float> buf (2, B); juce::MidiBuffer midi;
            // lineAt: the scheduling position (uiLine) reaches line 16; soundAt: the click is heard; shownAt (VDC, PW CP2 review s2): the
            // play line the screen draws (the heard position) reaches it; rawAt (the control): the same history read without compensation
            int shownAt = -1, rawAt = -1;
            auto measure = [&] (int& lineAt, int& soundAt)
            {
                r.proc->withLock ([&] { r.proc->player.stop(); });
                for (int k = 0; k < 400; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }   // (the latency's delay emptied)
                r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
                lineAt = soundAt = shownAt = rawAt = -1;
                for (int k = 0; k < 5000 && (soundAt < 0 || shownAt < 0); ++k)
                {
                    buf.clear(); r.proc->processBlock (buf, midi);
                    if (lineAt < 0 && r.proc->player.uiLine.load() >= 16) lineAt = k * B;
                    for (int i = 0; i < B && soundAt < 0; ++i) if (std::abs (buf.getSample (0, i)) > 0.02f) soundAt = k * B + i;
                    const auto heard = r.proc->player.shownAt (r.proc->audibleClock (false));
                    if (shownAt < 0 && heard.valid && heard.playing && heard.line >= 16) shownAt = k * B + B;
                    const auto raw = r.proc->player.shownAt (r.proc->player.sampleClock());
                    if (rawAt < 0 && raw.valid && raw.playing && raw.line >= 16) rawAt = k * B + B;
                }
                r.proc->withLock ([&] { r.proc->player.stop(); });
            };
            // (PW CP2 review s3, live audition) the keys play through the selected track (track 1 here) unless DIRECT AUDITION is on
            r.proc->player.jamTrack.store (0);
            float keyPeak = 0.0f;
            auto keyToSound = [&] (bool direct)
            {
                r.proc->player.directAudition.store (direct);
                for (int k = 0; k < 400; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }
                r.proc->withLock ([&] { r.proc->player.jamNoteOn (25, 0); });
                int at = -1; keyPeak = 0.0f;
                for (int k = 0; k < 3000 && (at < 0 || k * B < at + 400); ++k)
                {
                    buf.clear(); r.proc->processBlock (buf, midi);
                    for (int i = 0; i < B; ++i)
                    {
                        const float v = std::abs (buf.getSample (0, i));
                        if (at < 0 && v > 0.02f) at = k * B + i;
                        if (at >= 0) keyPeak = std::max (keyPeak, v);
                    }
                }
                r.proc->withLock ([&] { r.proc->player.jamAllOff(); });
                r.proc->player.directAudition.store (false);
                return at;
            };
            auto ms = [] (int smp) { return juce::String (smp / 48.0, 1) + " ms"; };
            int line0 = -1, sound0 = -1;
            measure (line0, sound0);
            const int key0 = keyToSound (false);
            const float peakTrack0 = keyPeak;
            const int keyDirect0 = keyToSound (true);
            const float peakDirect0 = keyPeak;
            const int off0 = sound0 - line0;
            line ("  PW item 55 measurement (Linux, offline, 48 kHz, " + juce::String (B) + "-sample blocks; the audio device's own latency is not included - native only):");
            line ("    no plug-in: compensated latency " + juce::String (r.proc->player.mixer().totalLatency()) + "; line 16 shown at sample " + juce::String (line0) + ", heard at "
                  + juce::String (sound0) + " - display leads by " + juce::String (off0) + " (" + ms (off0) + "); key to sound " + juce::String (key0) + " (" + ms (key0) + ")");
            bool made = line0 >= 0 && sound0 >= 0 && key0 >= 0 && keyDirect0 >= 0, agree = true, keyAgree = true;
            juce::String keyTable;
            float peakTrackMix = 0.0f, peakDirectMix = 0.0f;
            bool vdcOk = std::abs (shownAt - sound0) <= B, controlFails = true;   // (no plug-in: the 23-sample latency is under a block)
            juce::String vdcTable = "none " + juce::String (shownAt - sound0);
            juce::String table;
            struct Place { const char* name; int slot; };
            for (auto pl : { Place { "master insert", prv::masterSlot (0) }, Place { "instrument 01 insert (the one playing)", prv::instrumentSlot (0, 0) },
                             Place { "track 1 insert (the one playing)", prv::trackSlot (0, 0) }, Place { "track 2 insert (silent track)", prv::trackSlot (1, 0) },
                             Place { "return 1 insert", prv::returnSlot (0, 0) } })
            {
                mx.openEffect (pl.slot); pump (3);
                const int chosen = chooseTestEffect (mx, "PW LATENCY FX");
                for (int k = 0; k < 200 && r.proc->pluginAt (pl.slot) == nullptr; ++k) pump (5);
                r.proc->updateMixerEffects();
                for (int k = 0; k < 50; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }
                const int lat = r.proc->player.mixer().totalLatency();
                int ln = -1, snd = -1;
                measure (ln, snd);
                const int key = keyToSound (false);
                const float pkT = keyPeak;
                const int keyDirect = keyToSound (true);
                if (pl.slot == prv::trackSlot (1, 0)) { peakTrackMix = pkT; peakDirectMix = keyPeak; }   // (a mixer in use: the key on the track's path)
                const int off = snd - ln;
                vdcOk = vdcOk && shownAt >= 0 && std::abs (shownAt - snd) <= B;              // (the play line drawn with the sound)
                controlFails = controlFails && rawAt >= 0 && rawAt - snd < -B * 4;          // (uncompensated, it would lead by the latency)
                vdcTable << "; " << pl.name << " " << (shownAt - snd) << " (uncompensated " << (rawAt - snd) << ")";
                made = made && chosen >= 0 && r.proc->pluginAt (pl.slot) != nullptr && ln >= 0 && snd >= 0 && key >= 0;
                agree = agree && lat >= 3765 && std::abs ((off - off0) - lat) <= B;
                keyAgree = keyAgree && std::abs ((key - key0) - lat) <= B;   // (through the selected track: the song's own delay)
                keyTable << pl.name << " " << (key - key0) << " / direct " << (keyDirect - keyDirect0) << "; ";
                line ("    " + juce::String (pl.name) + " reporting 3765: compensated latency " + juce::String (lat) + "; display leads the sound by " + juce::String (off)
                      + " (" + ms (off) + ", " + juce::String ((off / 48.0) / 88.24, 2) + " of a 16th at 170 BPM); key to sound " + juce::String (key) + " (" + ms (key) + ")");
                table << pl.name << " " << lat << "/" << off << "/" << key << "; ";
                r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (pl.slot), prv::FxType::None); });
                r.proc->updateMixerEffects(); pump (3);
                for (int k = 0; k < 50; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }
            }
            // the device's latency and the manual calibration move the drawn line later by exactly what they say (display only)
            {
                mx.openEffect (prv::masterSlot (0)); pump (3);
                chooseTestEffect (mx, "PW LATENCY FX");
                for (int k = 0; k < 200 && r.proc->pluginAt (prv::masterSlot (0)) == nullptr; ++k) pump (5);
                r.proc->updateMixerEffects();
                for (int k = 0; k < 50; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }
                r.proc->deviceOutLatency.store (480); r.proc->visualOffsetMs.store (10);   // (a 480-sample device, +10 ms = 480 samples)
                int ln = -1, snd = -1;
                measure (ln, snd);
                const int late = shownAt - snd;
                r.proc->deviceOutLatency.store (0); r.proc->visualOffsetMs.store (0);
                vdcTable << "; device 480 + calibration 10 ms: " << late;
                vdcOk = vdcOk && std::abs (late - 960) <= B;
                r.proc->withLock ([&] { prv::initFxSlot (r.proc->song.mixer.slot (prv::masterSlot (0)), prv::FxType::None); });
                r.proc->updateMixerEffects(); pump (3);
            }
            line ("    VDC (drawn play line - sound, samples): " + vdcTable);
            check (vdcOk, "item 55 VDC: the play line drawn reaches the row when it is heard - within a block, wherever the latency is, with no latency too (the "
                          "one-tick lead gone); a device latency and the calibration move it by exactly their amount (" + vdcTable + ")");
            check (controlFails, "item 55 VDC control: the same history read without the compensation leads by the latency (so the check above can fail)");
            check (made, "item 55 measurement made (the latency plug-in at the master, instrument, track and return inserts; every onset found)");
            check (agree, "item 55 / NEW-056 confirmed by measurement: wherever the latency is, the display leads the sound by the whole compensated latency"
                          " (latency / display lead / key to sound, samples: " + table + ")");
            line ("    keys (added delay through track 1 / direct, samples): " + keyTable + " peak through the track " + juce::String (peakTrack0, 3) + ", direct " + juce::String (peakDirect0, 3));
            check (keyAgree, "live audition (PW CP2 review s3): a key through the selected track waits exactly what that track's notes wait, wherever the latency is ("
                             + keyTable + ")");
            check (peakTrackMix > 0.5f * peakDirectMix && peakTrackMix < 1.5f * peakDirectMix && peakTrack0 > 0.5f * peakDirect0 && peakTrack0 < 1.5f * peakDirect0,
                   "live audition: one path per key - through the track it is not doubled (peak " + juce::String (peakTrackMix, 3) + " / direct " + juce::String (peakDirectMix, 3) + ")");
        }
        // (PW CP3 review s2) VDC on Linux: a sample-rate change; a plug-in latency changing while it plays; the calibration kept as a setting
        {
            using namespace prv_test;
            prv::prefs().setValue ("visualOffsetMs", 30);
            Rig r (22);
            const bool calLoaded = r.proc->visualOffsetMs.load() == 30;
            prv::prefs().setValue ("visualOffsetMs", 0); prv::prefs().saveIfNeeded();
            r.proc->visualOffsetMs.store (0);
            auto& mx = r.ed->mixer;
            addTestPlugins (r.proc->pluginHost, { { "PW LATENCY FX", false, 480, 220, false, juce::Colour (0xff304050), 3765 } });
            r.proc->withLock ([&]
            {
                auto& sg = r.proc->song;
                auto& a = sg.instruments[0];
                a = prv::Instrument {}; a.name = "CLICK"; a.data.assign (24000, 0);
                for (int i = 0; i < 200; ++i) a.data[(size_t) i] = 20000;
                a.rate = 48000.0; a.natRate = 48000.0; a.volume = 64;
                for (auto& bl : sg.blocks) bl.clear();
                for (int l = 0; l < 64; l += 8) sg.blocks[0].at (l, 0) = prv::Cell { 25, 1, 0, 0 };   // (a click every 8 lines)
                sg.tempo = 125; sg.speed = 6; sg.sequence = { 0 };
            });
            // at 44.1 kHz (the device changed rate): the drawn line with the sound
            r.proc->prepareToPlay (44100, 480);
            const int B = 32;
            juce::AudioBuffer<float> buf (2, B); juce::MidiBuffer midi;
            // every click: (sound - the drawn line reaching its row), in samples
            auto clicks = [&] (int blocks, std::vector<int>& errs, std::function<void (int)> during)
            {
                errs.clear();
                int lastShown = -1, shownAt = -1, row = -1;
                long t = 0;
                for (int k = 0; k < blocks; ++k)
                {
                    if (during) during (k);
                    buf.clear(); r.proc->processBlock (buf, midi);
                    const auto h = r.proc->player.shownAt (r.proc->audibleClock (false));
                    if (h.valid && h.playing && h.line % 8 == 0 && h.line != lastShown) { shownAt = (int) (t + B); row = h.line; }
                    if (h.valid) lastShown = h.line;
                    for (int i = 0; i < B; ++i)
                        if (std::abs (buf.getSample (0, i)) > 0.02f && row >= 0 && shownAt >= 0) { errs.push_back ((int) (t + i) - shownAt); row = -1; shownAt = -1; break; }
                    t += B;
                }
            };
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            std::vector<int> e44;
            clicks (44100 * 6 / B, e44, nullptr);
            r.proc->withLock ([&] { r.proc->player.stop(); });
            bool rateOk = e44.size() >= 5;
            for (int e : e44) rateOk = rateOk && std::abs (e) <= B;
            r.proc->prepareToPlay (48000, 480);
            // a latency plug-in put on the master while it plays: after the change, each click again within a block
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            std::vector<int> eLat;
            clicks (48000 * 8 / B, eLat, [&] (int k)
            {
                if (k != 48000 * 2 / B) return;
                mx.openEffect (prv::masterSlot (0)); pump (3);
                chooseTestEffect (mx, "PW LATENCY FX");
                for (int j = 0; j < 200 && r.proc->pluginAt (prv::masterSlot (0)) == nullptr; ++j) pump (5);
                r.proc->updateMixerEffects();
            });
            r.proc->withLock ([&] { r.proc->player.stop(); });
            juce::String latErrs;
            for (int e : eLat) latErrs << e << " ";
            bool latOk = eLat.size() >= 4;
            for (size_t i = eLat.size() >= 2 ? eLat.size() - 2 : 0; i < eLat.size(); ++i) latOk = latOk && std::abs (eLat[i]) <= B;   // (the last clicks, settled)
            juce::String rateErrs;
            for (int e : e44) rateErrs << e << " ";
            line ("    VDC at 44.1 kHz (sound - drawn line, samples, per click): " + rateErrs + "; a 3,765-sample plug-in added on the master while playing: " + latErrs);
            check (rateOk && latOk && calLoaded, "item 55 VDC: right after a change to 44.1 kHz; settled again after a latency plug-in is added while playing; the calibration "
                                                 "kept as a setting (" + juce::String (calLoaded ? "loaded" : "NOT loaded") + ")");
        }
        // (PW CP3 review s3) live audition alike for a sample instrument and a built-in synth, from the keys and from MIDI: through the
        // selected track by default (a quiet track is heard quiet), DIRECT AUDITION out of the tracks; a held note keeps its track when
        // another is selected; a muted selected track - direct; a song playing a synth keeps its notes where they are when a key is played
        {
            Rig r (22);
            auto& pl = r.proc->player;
            r.proc->withLock ([&]
            {
                auto& sg = r.proc->song;
                sg.mixer.ch[1].volumeDb = -60.0f;   // (track 2: as quiet as a fader goes)
                for (auto& bl : sg.blocks) bl.clear();
                sg.blocks[0].at (0, 2) = prv::Cell { 25, 2, 0, 0 };   // (the REESE on track 3: one note held through the block)
                sg.sequence = { 0 }; sg.numTracks = 8;
            });
            r.proc->updateMixerEffects();
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            auto run = [&] (int blocks) { float pk = 0; double sum = 0; long n = 0;
                for (int k = 0; k < blocks; ++k) { buf.clear(); r.proc->processBlock (buf, midi); midi.clear();
                    for (int i = 0; i < 480; ++i) { const float v = buf.getSample (0, i); pk = std::max (pk, std::abs (v)); sum += v * v; ++n; } }
                return std::make_pair (pk, std::sqrt (sum / std::max (1L, n))); };
            auto settleQuiet = [&] { r.proc->withLock ([&] { pl.jamAllOff(); }); run (300); };
            auto keyPeak = [&] (int instr, int track, bool direct, bool viaMidi)
            {
                settleQuiet();
                pl.jamTrack.store (track); pl.directAudition.store (direct);
                if (viaMidi) { r.proc->jamInstrument.store (instr); midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0); }
                else r.proc->withLock ([&] { pl.jamNoteOn (37, instr); });
                const float pk = run (40).first;
                pl.directAudition.store (false);
                return pk;
            };
            juce::String table;
            bool alike = true;
            for (int instr : { 0, 1 })
                for (bool viaMidi : { false, true })
                {
                    const float loud = keyPeak (instr, 0, false, viaMidi), quiet = keyPeak (instr, 1, false, viaMidi), direct = keyPeak (instr, 1, true, viaMidi);
                    table << (instr == 0 ? "sample" : "REESE") << (viaMidi ? " MIDI" : " keys") << ": track 1 " << juce::String (loud, 3) << ", quiet track 2 "
                          << juce::String (quiet, 4) << ", direct " << juce::String (direct, 3) << "; ";
                    alike = alike && loud > 0.02f && quiet < loud * 0.05f && direct > loud * 0.5f;
                }
            line ("    live audition (output peaks): " + table);
            check (alike, "live audition alike for a sample instrument and a built-in synth, keys and MIDI: through the selected track (quiet on a quiet track), "
                          "DIRECT AUDITION out of the tracks (" + table + ")");
            // a held note keeps its track when another track is selected (sample and synth)
            bool held = true;
            for (int instr : { 0, 1 })
            {
                settleQuiet();
                pl.jamTrack.store (0);
                r.proc->withLock ([&] { pl.jamNoteOn (37, instr); });
                const float before = run (20).first;
                pl.jamTrack.store (1);
                const float after = run (20).first;
                held = held && before > 0.02f && after > before * 0.3f;
                table = table + "held " + juce::String (instr) + ": " + juce::String (before, 3) + " -> " + juce::String (after, 3) + "; ";
            }
            // a muted selected track: the key is heard (direct)
            settleQuiet();
            pl.mute[1].store (true);
            const float mutedSel = keyPeak (0, 1, false, false);
            pl.mute[1].store (false);
            check (held && mutedSel > 0.02f, "live audition: a held note stays on its track when another is selected; a muted selected track - the key is heard direct ("
                   + table + "muted selected " + juce::String (mutedSel, 3) + ")");
            // the song playing the REESE on track 3: a key on it with the quiet track selected doesn't move the song's notes
            settleQuiet();
            r.proc->withLock ([&] { pl.playSong (0, 0); });
            run (100);
            const double songAlone = run (200).second;
            pl.jamTrack.store (1);
            r.proc->withLock ([&] { pl.jamNoteOn (49, 1); });
            const double withKey = run (200).second;
            r.proc->withLock ([&] { pl.jamAllOff(); pl.stop(); });
            line ("    the song's REESE alone RMS " + juce::String (songAlone, 4) + ", with a key on it (quiet track selected) " + juce::String (withKey, 4));
            check (songAlone > 0.005 && withKey > songAlone * 0.7, "live audition: a key on an instrument the song is playing leaves the song's notes on their track");
        }
        // item 20: CLEAR BLOCK - asks first, says where else the song plays the block, clears its notes and commands only, one undo
        {
            Rig r (22);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
            r.proc->withLock ([&] { song.sequence = { 0, 1, 0, 2, 0 }; song.blocks[0].name = "VERSE"; });
            st.block = 0; ed.refreshAll(); pump (3);
            const int lines0 = song.blocks[0].lines, nBlocks = (int) song.blocks.size();
            auto notes = [&] (int b) { int n = 0; const auto& bl = song.blocks[(size_t) b]; for (int l = 0; l < bl.lines; ++l) for (int t = 0; t < prv::kMaxTracks; ++t) n += ! bl.at (l, t).isEmpty(); return n; };
            const int before = notes (0), other = notes (1);
            auto saved = prv::ui::menuHook(); juce::StringArray asked; juce::String title; std::function<void (int)> answer;
            prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)> f) { title = t; asked = names; answer = f; };
            ed.blockPanel.clearBlockAsk(); pump (2);
            const bool warned = title.contains ("3 POSITIONS (000, 002, 004)") && title.contains ("VERSE") && asked.size() == 2 && notes (0) == before;
            if (answer) answer (1); pump (2);
            const bool cancelled = notes (0) == before;
            ed.blockPanel.clearBlockAsk(); if (answer) answer (0); pump (2);
            const bool cleared = notes (0) == 0 && song.blocks[0].lines == lines0 && song.blocks[0].name == "VERSE" && (int) song.blocks.size() == nBlocks
                                 && song.sequence == std::vector<int> ({ 0, 1, 0, 2, 0 }) && notes (1) == other;
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            const bool undone = notes (0) == before;
            // the other ways in: the pattern's right-click (track / line menu) and the main menu's command list
            title = {}; if (ed.pattern.onClearBlock) ed.pattern.onClearBlock(); pump (2);
            const bool viaPattern = title.startsWith ("CLEAR BLOCK 000");
            bool inList = false;
            for (auto& a : ed.paletteItems()) inList = inList || a.name.startsWith ("CLEAR BLOCK");
            prv::ui::menuHook() = saved;
            check (warned && cancelled && cleared && undone && viaPattern && inList && before > 0,
                   "item 20: CLEAR BLOCK asks first and names the song's 3 positions of the block; CANCEL clears nothing; CLEAR empties its notes and "
                   "commands only (lines, name, the block and the song's positions stay; other blocks untouched); one undo brings them back; also on the "
                   "pattern's right-click and in the command list (" + title.upToFirstOccurrenceOf ("?", true, false) + ")");
        }
        // item 43 (POLAR): a block the song plays more than once - a chain link and its count in the sequence list, a tooltip naming the
        // other positions, SHOW ALL OCCURRENCES and GO TO ITS NEXT OCCURRENCE; the other skins unchanged
        {
            bool polarOk = false, mutOk = false;
            juce::String why;
            for (int skin : { 22, 21 })
            {
                Rig r (skin);
                auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song;
                r.proc->withLock ([&] { song.sequence = { 0, 1, 0, 2, 0 }; });
                st.seqPos = 0; ed.refreshAll(); pump (3);
                auto& lst = ed.sequence.list;
                const auto b0 = lst.getRowBadge (0), b1 = lst.getRowBadge (1), b4 = lst.getRowBadge (4);
                const auto tip = lst.getRowTooltip (2);
                if (skin == 22)
                {
                    ed.sequence.nextOccurrence(); const int p1 = st.seqPos;
                    ed.sequence.nextOccurrence(); const int p2 = st.seqPos;
                    ed.sequence.nextOccurrence(); const int p3 = st.seqPos;
                    polarOk = b0 == "x3" && b1.isEmpty() && b4 == "x3" && tip.contains ("PLAYED 3 TIMES") && tip.contains ("ALSO AT 000, 004") && p1 == 2 && p2 == 4 && p3 == 0;
                    why = "badges '" + b0 + "' / '" + b1 + "' / '" + b4 + "', next " + juce::String (p1) + " " + juce::String (p2) + " " + juce::String (p3) + "; " + tip;
                }
                else mutOk = b0.isEmpty() && b4.isEmpty();
            }
            check (polarOk && mutOk, "item 43: POLAR's sequence list marks a reused block (chain link, x3), its tooltip names the other positions, GO TO ITS NEXT "
                                     "OCCURRENCE goes round them; MUTATOR unchanged (" + why + ")");
        }
        // item 43 (owner-approved 21 Dec): the marks follow every change - CLONE IN PLACE makes a position its own, DEL takes one away, the
        // arrows move one, and UNDO puts each back
        {
            Rig r (22);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& sq = ed.sequence; auto& lst = sq.list;
            r.proc->withLock ([&] { song.sequence = { 0, 1, 0, 2, 0 }; });
            st.seqPos = 0; ed.refreshAll(); pump (3);
            juce::StringArray steps;
            auto marks = [&] { juce::String m; for (int i = 0; i < (int) song.sequence.size(); ++i) m << (lst.getRowBadge (i).isEmpty() ? "-" : lst.getRowBadge (i)) << (i + 1 < (int) song.sequence.size() ? " " : ""); return m; };
            const auto m0 = marks();
            st.seqPos = 2; ed.refreshAll(); sq.cloneInPlace(); ed.refreshAll(); pump (2);
            const auto mClone = marks();                                   // (position 2 now plays its own copy)
            st.seqPos = 4; ed.refreshAll(); sq.delBtn.triggerClick(); settle(); ed.refreshAll(); pump (2);
            const auto mDel = marks();                                     // (block 0 is left at one position: no mark)
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            const auto mUndoDel = marks();
            st.seqPos = 1; ed.refreshAll(); sq.upBtn.triggerClick(); settle(); ed.refreshAll(); pump (2);
            const auto mMove = marks();                                    // (block 1 moved up: block 0's two positions keep their marks)
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            const auto mBack = marks();
            const juce::String why = m0 + " | clone " + mClone + " | del " + mDel + " | undo " + mUndoDel + " | move " + mMove + " | undo all " + mBack;
            check (m0 == "x3 - x3 - x3" && mClone == "x2 - - - x2" && mDel == "- - - -" && mUndoDel == "x2 - - - x2" && mMove == "- x2 - - x2" && mBack == m0,
                   "item 43: the reused-block marks after CLONE IN PLACE, DEL, a move and UNDO (" + why + ")");
        }
        // items 22 + 54 (POLAR proof): the five states kept apart - the selected instrument (its row), the tracks that play it in the song
        // and in this block (its row's numbers; its tracks' headers and banks outlined), triggered (a ring) and sounding (the lamp) at the
        // heard time; a volume-0 note triggers without sounding; MUTATOR unchanged
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& song = r.proc->song; auto& pat = ed.pattern; auto& ins = ed.instruments;
            r.proc->withLock ([&]
            {
                song.numTracks = 16;
                auto& hat = song.instruments[2]; hat.name = "SILENT"; hat.data.assign (4800, (int16_t) 12000); hat.loopLength = 0;
                song.blocks[0].at (0, 2) = prv::Cell { 25, 3, 0xC, 0x00 };   // (03 at volume 0, track 3)
                song.blocks[1].at (4, 11) = prv::Cell { 25, 1, 0, 0 };       // (01 on track 12 too, in block 1)
            });
            st.block = 0; st.instrument = 0; st.track = 0; ed.refreshAll(); ed.resized(); pump (3);
            ed.actUsageBlock = -2;   // (the edits above: the timer takes them within half a second - at once here)
            ed.tickActivity(); pump (3);
            const uint32_t sel1 = pat.instrumentTracks();
            const auto tip = ins.list.getRowTooltip (0), tipHat = ins.list.getRowTooltip (2), tipNone = ins.list.getRowTooltip (5);
            // the outline: the accent colour along the top edge of track 1's header, not along track 3's
            auto img = pat.createComponentSnapshot (pat.getLocalBounds(), true, 1.0f);
            const auto acc = prv::ui::modern::live().accent;
            auto edgeHits = [&] (int slot)
            {
                const auto h = pat.headerRect (slot).toNearestInt();
                int hits = 0;
                for (int x = h.getX() + h.getWidth() / 4; x < h.getRight() - h.getWidth() / 4; ++x)
                    for (int y = h.getY(); y < h.getY() + 4; ++y)
                    {
                        const auto c = img.getPixelAt (x, y);
                        if (std::abs (c.getRed() - acc.getRed()) + std::abs (c.getGreen() - acc.getGreen()) + std::abs (c.getBlue() - acc.getBlue()) < 60) { ++hits; break; }
                    }
                return hits;
            };
            const int e1 = edgeHits (0), e3 = edgeHits (2);
            // activity, while the song plays
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            for (int k = 0; k < 8; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }
            ed.tickActivity();
            const uint64_t snd = ins.actSounding, trg = ins.actTriggered;
            for (int k = 0; k < 40; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }
            ed.tickActivity();
            const uint64_t trgLater = ins.actTriggered;
            r.proc->withLock ([&] { r.proc->player.stop(); });
            st.instrument = 1; ed.tickActivity();
            const uint32_t sel2 = pat.instrumentTracks();
            const float zoneOn = ins.list.rowStatusW;
            juce::String why = "tracks " + juce::String::toHexString ((int) sel1) + " / " + juce::String::toHexString ((int) sel2) + ", edges " + juce::String (e1) + " / "
                             + juce::String (e3) + ", sounding " + juce::String::toHexString ((juce::int64) snd) + ", triggered " + juce::String::toHexString ((juce::int64) trg)
                             + " then " + juce::String::toHexString ((juce::int64) trgLater) + ", zone " + juce::String (zoneOn, 0) + "; " + tip;
            check (sel1 == (1u | (1u << 11)) && sel2 == 0x2u && tip.contains ("PLAYED ON TRACKS 1, 12 IN THE SONG - TRACK 1 IN THIS BLOCK") && tipHat.contains ("TRACK 3 IN THIS BLOCK")
                   && tipNone.contains ("NOT PLAYED IN THE SONG") && zoneOn > 0 && e1 > 10 && e3 == 0,
                   "items 22 + 54: 01's tracks (1 and 12) outlined in the headers - track 1 yes, track 3 no; its row's numbers and tooltip: the song's tracks and this "
                   "block's; another instrument, its own tracks (" + why + ")");
            check ((snd & 1u) != 0 && (snd & 2u) != 0 && (trg & 4u) != 0 && (snd & 4u) == 0 && (trgLater & 4u) == 0,
                   "items 22 + 54: playing - 01 (sample) and 02 (built-in synth) sounding; 03's volume-0 note triggered (a ring) but not sounding; the ring goes after 120 ms");
            // 16 tracks in banks: the bank 9-16 is outlined for 01 (a pixel check on the bank bar)
            st.instrument = 0; ed.tickActivity(); ed.resized(); pump (3);
            juce::String bankWhy = "banks " + juce::String (ed.bankBar.banks());
            bool bankOk = false;
            if (ed.bankBar.isVisible() && ed.bankBar.banks() >= 2)
            {
                auto bimg = ed.bankBar.createComponentSnapshot (ed.bankBar.getLocalBounds(), true, 1.0f);
                const auto br = ed.bankBar.bankRect (1).toNearestInt();
                int hits = 0;
                for (int x = br.getX() + br.getWidth() / 4; x < br.getRight() - br.getWidth() / 4; ++x)
                    for (int y = br.getY(); y < br.getY() + 5; ++y)
                    {
                        const auto c = bimg.getPixelAt (x, y);
                        if (std::abs (c.getRed() - acc.getRed()) + std::abs (c.getGreen() - acc.getGreen()) + std::abs (c.getBlue() - acc.getBlue()) < 60) { ++hits; break; }
                    }
                bankOk = hits > 5; bankWhy << ", edge " << hits;
            }
            check (bankOk, "item 22: with 16 tracks the bank holding track 12 (9-16) is outlined for 01 (" + bankWhy + ")");
            // MUTATOR: none of it
            ed.setSkin (21); ed.resized(); pump (3); ed.tickActivity();
            check (! ins.activityShown() && ins.list.rowStatusW == 0 && pat.instrumentTracks() == 0 && ins.list.getRowTooltip (0).isEmpty(),
                   "items 22 + 54: MUTATOR - no status zone, no outline, no tooltip (as before)");
        }
        // item 46 (POLAR): NOTES beside EDIT in the sequence panel opens the song's own notes (the main menu's SONG NOTES), lit while open
        {
            bool ok = true; juce::String why;
            for (auto size : { juce::Point<int> { 1024, 700 }, juce::Point<int> { 1440, 940 }, juce::Point<int> { 2056, 1224 } })
            {
                Rig r (22, size.x, size.y);
                auto& ed = *r.ed; auto& sq = ed.sequence;
                const auto nb = sq.notesBtn.getBounds(), eb = sq.editMenuBtn.getBounds();
                bool inMenu = false; for (auto& it : sq.editMenuItems()) inMenu = inMenu || it.first.startsWith ("SONG NOTES");
                const bool placed = sq.notesBtn.isVisible() ? (nb.getX() >= eb.getRight() && std::abs (nb.getCentreY() - eb.getCentreY()) <= 2
                                                                && sq.getLocalBounds().contains (nb) && ! nb.intersects (eb) && ! inMenu)
                                                             : (size.x < 1440 && inMenu);   // (no room in the row: in EDIT's menu instead)
                sq.notesBtn.triggerClick(); settle(); pump (3);
                const bool opened = ed.notes.isOpen() && ! ed.notes.showingFeedback() && sq.notesBtn.getToggleState();
                sq.notesBtn.triggerClick(); settle(); pump (3);
                const bool closed = ! ed.notes.isOpen() && ! sq.notesBtn.getToggleState();
                ok = ok && placed && opened && closed;
                why << size.x << ": " << nb.toString() << " after EDIT " << eb.toString() << " in " << sq.getLocalBounds().toString() << (opened ? " opens" : " NOT OPENED") << (closed ? ", closes; " : ", NOT CLOSED; ");
            }
            Rig m (21);
            check (ok && ! m.ed->sequence.notesBtn.isVisible(), "item 46: POLAR's NOTES beside EDIT (same row, inside the panel; where the row has no room - 1024 wide - SONG NOTES leads EDIT's menu) "
                                                                 "opens SONG NOTES - not BUGS & REQUESTS - lit while open, again closes it, at 3 sizes; MUTATOR: no NOTES key (" + why + ")");
        }
        // item 35: a favourite added in the plug-in list keeps the list where it was (the same plug-in at the top), the selection, the search;
        // the old refresh (kept for a search change) jumps - the control
        {
            Rig r (22);
            auto& mx = r.ed->mixer;
            auto& known = r.proc->pluginHost.known;
            std::vector<juce::PluginDescription> fakes;
            for (int k = 0; k < 40; ++k)
            {
                juce::PluginDescription d; d.name = "PW35 TEST FX " + juce::String (k).paddedLeft ('0', 2); d.manufacturerName = "TEST"; d.pluginFormatName = "VST3";
                d.fileOrIdentifier = "/tmp/pw35/" + juce::String (k) + ".vst3"; d.uniqueId = 35000 + k; d.isInstrument = false;
                known.addType (d); fakes.push_back (d);
            }
            mx.pluginSearch.setQuery ("PW35");
            mx.refreshPluginList();
            mx.pluginList.setBounds (0, 0, 400, (int) (mx.pluginList.rowHeight() * 10));
            mx.pluginList.setScrollTop (20); mx.pluginList.selected = 23;
            const juce::String topBefore = mx.pluginRowText (20); const std::string selBefore = prv::PluginHost::keyFor (mx.pluginChoices[23]);
            const auto starred = mx.pluginChoices[23];
            prv::ui::PluginSearchBar::toggleFavourite (starred);
            mx.refreshPluginList (true, prv::PluginHost::keyFor (starred));
            const int topNow = mx.pluginList.scrollTop();
            const bool same = mx.pluginRowText (topNow) == topBefore && prv::PluginHost::keyFor (mx.pluginChoices[(size_t) mx.pluginList.selected]) == selBefore
                              && mx.pluginSearch.query == "PW35" && mx.pluginRowText (0).startsWith ("* ");
            // the control: the same star with the refresh a search change does (ensureVisible on the selection, which moved to the top) -
            // the jump this prevents
            prv::ui::PluginSearchBar::toggleFavourite (starred);   // (back as it was)
            mx.refreshPluginList (true, prv::PluginHost::keyFor (starred));
            mx.pluginList.setScrollTop (20); mx.pluginList.selected = 23;
            prv::ui::PluginSearchBar::toggleFavourite (starred);
            mx.refreshPluginList();
            const int jumped = mx.pluginList.scrollTop();
            prv::ui::PluginSearchBar::toggleFavourite (starred);   // (the favourites as they were)
            for (auto& d : fakes) known.removeType (d);
            mx.pluginSearch.setQuery ({});
            check (same && jumped == 0, "item 35: ADD TO FAVOURITES keeps the plug-in list where it was (top row '" + topBefore.trim() + "' still at the top: row " + juce::String (topNow)
                                        + "), the selection and the search; the starred one moves to the top of the list. Control: the old refresh jumps to row " + juce::String (jumped));
        }
        // item 30 (owner 21 Dec: kept in the song, v43): replacing a sample opens the browser where it came from, on its file - also after the
        // song is saved and reopened, and after the song's folder moves with its samples (found from the song's folder); a folder gone: the
        // last folder, said; undo brings the earlier origin back; a song without paths stays as it was (not v43); a cleared instrument forgets
        {
            Rig r (22);
            auto& ed = *r.ed; auto& br = ed.browser; auto& proc = *r.proc;
            const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pw30_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
            const auto project = root.getChildFile ("project"), a = project.getChildFile ("kits"), b = root.getChildFile ("other");
            a.createDirectory(); b.createDirectory();
            auto writeWav = [] (const juce::File& f)
            {
                juce::WavAudioFormat wav; std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
                std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), 44100, 1, 16, {}, 0));
                if (w == nullptr) return; os.release();
                juce::AudioBuffer<float> buf (1, 4410); for (int i = 0; i < 4410; ++i) buf.setSample (0, i, 0.5f * std::sin (i * 0.1f));
                w->writeFromAudioSampleBuffer (buf, 0, 4410);
            };
            writeWav (a.getChildFile ("a_hat.wav")); writeWav (a.getChildFile ("b_kick.wav")); writeWav (b.getChildFile ("snare.wav"));
            juce::String said; br.onStatus = [&said] (const juce::String& m) { said = m; };
            // a song without any origin saves as before (not v43)
            const auto plainFile = root.getChildFile ("plain.prv");
            ed.writeSongTo (plainFile, false); ed.waitForSave();
            const int plainVersion = prv::songFileVersion (plainFile);
            proc.editorState.instrument = 2;
            br.setDirectory (a);
            int kickRow = -1; for (int i = 0; i < (int) br.entries.size(); ++i) if (br.entries[(size_t) i].file.getFileName() == "b_kick.wav") kickRow = i;
            br.selectRow (kickRow, false); const bool loaded = br.loadSelected();
            answerLoad (ed, 0);   // (PW.4 C06: an instrument with a sound asks - KEEP SETTINGS & LOAD)
            const bool kept = juce::String (proc.song.instruments[2].sourcePath) == a.getChildFile ("b_kick.wav").getFullPathName().replaceCharacter ('\\', '/');
            br.setDirectory (b);                                          // (the last folder is another now)
            br.opened();
            const bool atOrigin = br.dir == a && br.selected == kickRow && said.contains ("THE FOLDER IT CAME FROM");
            // undo: another sample loaded on top, then UNDO - the kick's origin is back
            br.setDirectory (b); int snareRow = -1; for (int i = 0; i < (int) br.entries.size(); ++i) if (br.entries[(size_t) i].file.getFileName() == "snare.wav") snareRow = i;
            br.selectRow (snareRow, false); br.loadSelected();
            answerLoad (ed, 0);
            const bool snareNow = juce::String (proc.song.instruments[2].sourcePath).endsWith ("snare.wav");
            proc.history.undo(); ed.refreshAll(); pump (2);
            const bool undone = juce::String (proc.song.instruments[2].sourcePath).endsWith ("b_kick.wav");
            // saved inside the project folder: v43, the path from the song's folder written; reopened: the browser still opens there
            const auto songFile = project.getChildFile ("song.prv");
            ed.writeSongTo (songFile, false); ed.waitForSave();
            const int v = prv::songFileVersion (songFile);
            proc.withLock ([&] { proc.song.instruments[2].sourcePath.clear(); });   // (forget it here: only the file has it now)
            const bool reopened = ed.loadSongFrom (songFile);
            const bool relSaved = proc.song.instruments[2].sourceRel == "kits/b_kick.wav";
            br.setDirectory (b); said.clear(); br.opened();
            const bool afterReopen = br.dir == a && said.contains ("THE FOLDER IT CAME FROM");
            // the project folder moved (with its samples): found from the song's folder
            const auto moved = root.getChildFile ("moved_project");
            project.moveFileTo (moved);
            ed.loadSongFrom (moved.getChildFile ("song.prv"));
            br.setDirectory (b); said.clear(); br.opened();
            const bool relocated = br.dir == moved.getChildFile ("kits") && proc.sampleSourceOf (2) == moved.getChildFile ("kits").getChildFile ("b_kick.wav");
            // gone: the samples' folder deleted - the last folder, said
            moved.getChildFile ("kits").deleteRecursively();
            br.setDirectory (b); said.clear(); br.opened();
            const bool gone = br.dir == b && said.contains ("NOT THERE NOW");
            // an embedded sample with no known origin: none; a cleared instrument forgets
            const bool embedded = proc.sampleSourceOf (0) == juce::File();
            proc.withLock ([&] { proc.song.instruments[2] = prv::Instrument {}; });
            const bool cleared = proc.sampleSourceOf (2) == juce::File() && ! proc.song.needsV43();
            root.deleteRecursively();
            check (plainVersion > 0 && plainVersion < 43 && loaded && kept && atOrigin && snareNow && undone && v == 43 && reopened && relSaved && afterReopen && relocated && gone
                   && embedded && cleared,
                   "item 30: 03's sample origin kept in the song - the browser opens there, on its file; undo brings the earlier origin back; saved: v43 "
                   "(a song without origins: v" + juce::String (plainVersion) + "), with its path from the song's folder; reopened, and after the project "
                   "folder moved, found again; samples' folder gone: the last folder, said; embedded / cleared: none (" + said + ")");
        }
        // CP7 review s2B: a save that would turn an older file into v43 first keeps that file and checks the copy; when the copy fails (no
        // permission, no room, the drive gone - planted), nothing is saved over it and SAVE AS is offered; a part-copy is removed; a save that
        // fails after a good copy leaves the original as it was and the copy beside it
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pw_backup_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
            dir.createDirectory();
            const auto song = dir.getChildFile ("older.prv");
            ed.writeSongTo (song, false); ed.waitForSave(); ed.finishSaving();
            juce::MemoryBlock original; song.loadFileAsData (original);
            const int was = prv::songFileVersion (song);
            proc.withLock ([&] { proc.song.instruments[0].sourcePath = "/somewhere/amen.wav"; });   // (now it needs v43)
            auto unchanged = [&] { juce::MemoryBlock now; song.loadFileAsData (now); return now == original; };
            auto copies = [&] { return dir.findChildFiles (juce::File::findFiles, false, "*before sample folders*").size(); };
            juce::StringArray why;
            // 1. the copy fails (no permission / no room / the drive gone - planted): not saved, the file unchanged, no copy left
            PaulaEditor::backupFaultHook() = [] (const juce::File&) { return true; };
            ed.writeSongTo (song, false); ed.waitForSave(); ed.finishSaving();
            const bool refused = unchanged() && copies() == 0 && ed.statusLabel.getText().contains ("NOT SAVED") && ed.statusLabel.getText().contains ("SAVE AS");
            why.add ("copy fails: " + juce::String (refused ? "refused, unchanged" : "NOT REFUSED"));
            // 2. a part-copy (written, then the failure): removed, not left as a "backup"
            PaulaEditor::backupFaultHook() = [] (const juce::File& keep) { keep.replaceWithText ("half"); return true; };
            ed.writeSongTo (song, false); ed.waitForSave(); ed.finishSaving();
            const bool partGone = unchanged() && copies() == 0;
            why.add ("part-copy: " + juce::String (partGone ? "removed" : "LEFT"));
            PaulaEditor::backupFaultHook() = nullptr;
            // 3. a good copy, then the save itself fails (interrupted - planted at its write): the original unchanged, the copy beside it
            prv::saveFaultHook() = [] (prv::SaveStep st) { return st == prv::SaveStep::WriteTemp; };
            ed.writeSongTo (song, false); ed.waitForSave(); ed.finishSaving();
            prv::saveFaultHook() = nullptr;
            const auto kept = dir.findChildFiles (juce::File::findFiles, false, "*before sample folders*");
            juce::MemoryBlock keptBytes; if (kept.size() == 1) kept[0].loadFileAsData (keptBytes);
            const bool interrupted = unchanged() && kept.size() == 1 && keptBytes == original;
            why.add ("interrupted save: " + juce::String (interrupted ? "original and copy intact" : "NOT INTACT"));
            for (auto& f : kept) f.deleteFile();
            // 5. (CP8 review C) a copy the system reported good but that came out different - one byte flipped, the same size and still the
            // older version (what the CP8 check looked at): caught byte for byte, not saved, removed. Control: size + version alone accepted it
            bool sizeAndVersionPassed = false;
            PaulaEditor::backupTamperHook() = [&sizeAndVersionPassed, &song, was] (const juce::File& keep)
            {
                juce::MemoryBlock m; keep.loadFileAsData (m);
                auto* b = static_cast<uint8_t*> (m.getData()); b[m.getSize() / 2] ^= 0x40;
                keep.replaceWithData (m.getData(), m.getSize());
                sizeAndVersionPassed = keep.getSize() == song.getSize() && prv::songFileVersion (keep) == was;
            };
            ed.writeSongTo (song, false); ed.waitForSave(); ed.finishSaving();
            const bool flipped = unchanged() && copies() == 0 && ed.statusLabel.getText().contains ("DIDN'T MATCH") && ed.statusLabel.getText().contains ("SAVE AS");
            why.add ("flipped byte: " + juce::String (flipped ? "caught" : "NOT CAUGHT") + (sizeAndVersionPassed ? " (size + version alone passed it)" : " (control didn't apply)"));
            // 6. a short copy (the disk filled part-way - planted): caught, removed
            PaulaEditor::backupTamperHook() = [] (const juce::File& keep) { juce::MemoryBlock m; keep.loadFileAsData (m); keep.replaceWithData (m.getData(), m.getSize() / 3); };
            ed.writeSongTo (song, false); ed.waitForSave(); ed.finishSaving();
            const bool shortCopy = unchanged() && copies() == 0 && ed.statusLabel.getText().contains ("NOT SAVED");
            why.add ("short copy: " + juce::String (shortCopy ? "caught" : "NOT CAUGHT"));
            PaulaEditor::backupTamperHook() = nullptr;
            // 4. all well: the copy kept (byte for byte, still the older version - it opens in Mac R3), the song saved as v43
            ed.writeSongTo (song, false); ed.waitForSave(); ed.finishSaving();
            const auto kept2 = dir.findChildFiles (juce::File::findFiles, false, "*before sample folders*");
            juce::MemoryBlock kb; if (kept2.size() == 1) kept2[0].loadFileAsData (kb);
            const bool good = kept2.size() == 1 && kb == original && prv::songFileVersion (kept2[0]) == was && prv::songFileVersion (song) == 43;
            why.add ("good: " + juce::String (good ? "copy kept, v43 saved" : "NOT AS EXPECTED"));
            dir.deleteRecursively();
            check (was > 0 && was < 43 && refused && partGone && interrupted && good && flipped && sizeAndVersionPassed && shortCopy,
                   "CP7 review s2B: an older file is only replaced after its copy is made and checked - a failed or part copy: not saved, the file unchanged, "
                   "SAVE AS offered; a save interrupted after the copy: both intact; all well: the older copy kept byte for byte (" + why.joinIntoString ("; ") + ")");
        }
        // CP8 review A: the FX clipboard knows which song an effect came from - a CUT pasted into the same song moves it (id and automation
        // follow); into another song (another window, NEW SONG / a song loaded, the same file reopened) it is a new effect with a new id, never
        // joined to that song's targets holding the same number; a second paste, and a paste after UNDO, are copies
        {
            Rig r (22), other (22);
            auto setUp = [] (PaulaProcessor& pr, bool orphanWithSameId)
            {
                pr.withLock ([&]
                {
                    auto& sg = pr.song;
                    prv::initFxSlot (sg.mixer.slot (prv::trackSlot (0, 0)), prv::FxType::Filter);
                    prv::AutoLane l; l.target = prv::trackSlot (0, 0); l.param = 3; l.points = { { 0.0f, 1.0f, 0.0f }, { 15.0f, 0.0f, 0.0f } };
                    sg.blocks[0].lanes.clear(); sg.blocks[0].lanes.push_back (l);
                });
                pr.updateMixerEffects();   // (the lane bound to the filter's id)
                if (orphanWithSameId) { pr.withLock ([&] { pr.song.mixer.slot (prv::trackSlot (0, 0)) = prv::FxSlot {}; }); pr.updateMixerEffects(); }   // (its effect gone: the lane kept, silent)
            };
            const int s0 = prv::trackSlot (0, 0), s2 = prv::trackSlot (0, 2), s4 = prv::trackSlot (1, 0);
            auto run = [] (Rig& rg, int slot, const juce::String& starts) { for (auto& x : rg.ed->mixer.slotMenuItems (slot)) if (x.name.startsWith (starts)) { x.action(); pump (2); return true; } return false; };
            auto laneLive = [] (PaulaProcessor& pr) { const auto& l = pr.song.blocks[0].lanes[0]; return prv::fxid::live (pr.song.mixer, l.target, l.fxId); };
            setUp (*r.proc, false);
            setUp (*other.proc, true);   // (the other song: a lane whose effect is gone, holding the same id number as r's filter)
            const uint32_t id0 = r.proc->song.mixer.slot (s0).fxId;
            const bool sameNumber = other.proc->song.blocks[0].lanes[0].fxId == id0;
            // 1. same song: CUT, PASTE -> moved (same id), the lane follows and plays
            run (r, s0, "CUT EFFECT"); run (r, s2, "PASTE EFFECT");
            const bool moved = r.proc->song.mixer.slot (s2).fxId == id0 && r.proc->song.blocks[0].lanes[0].target == s2 && laneLive (*r.proc);
            // 2. a second paste: a copy (a new id), the lane stays with the first
            run (r, s4, "PASTE EFFECT");
            const bool second = r.proc->song.mixer.slot (s4).fxId != id0 && r.proc->song.mixer.slot (s4).fxId != 0 && r.proc->song.blocks[0].lanes[0].target == s2;
            // 3. CUT in r, PASTE in the other window's song: a new id - the other song's orphan lane with that number stays silent
            run (r, s2, "CUT EFFECT");
            // control: the CP8 rule alone (a CUT effect whose id no effect in the song holds) would have MOVED it into the other song - and woken
            // that song's orphan lane holding the same number
            bool oldRuleWouldMove = prv::ui::fxSlotClipCut() && prv::ui::fxSlotClip().fxId == id0;
            for (int i = 0; i < prv::kTotalSlots; ++i) if (other.proc->song.mixer.slot (i).fxId == id0) oldRuleWouldMove = false;
            run (other, prv::trackSlot (0, 1), "PASTE EFFECT");
            const auto& om = other.proc->song.mixer;
            const bool otherNew = om.slot (prv::trackSlot (0, 1)).fxId != 0 && om.slot (prv::trackSlot (0, 1)).fxId != id0 && ! laneLive (*other.proc)
                                  && other.proc->song.blocks[0].lanes[0].target == s0;
            // 4. CUT in r, NEW SONG in r (replaceSong), PASTE: a new id
            r.proc->history.undo(); r.ed->refreshAll(); pump (2);   // (the CUT undone: the filter back at s2 with its id)
            const bool undoBack = r.proc->song.mixer.slot (s2).fxId == id0;
            run (r, s2, "CUT EFFECT");
            const auto songBefore = r.proc->songInstance;
            { auto fresh = std::make_unique<prv::Song> (r.proc->song); r.proc->replaceSong (std::move (*fresh)); r.ed->refreshAll(); pump (2); }   // (the same song's contents, opened again)
            run (r, prv::trackSlot (0, 1), "PASTE EFFECT");
            const auto& rm = r.proc->song.mixer;
            const bool reopenedNew = r.proc->songInstance != songBefore && rm.slot (prv::trackSlot (0, 1)).fxId != id0 && ! laneLive (*r.proc);
            // 5. CUT, UNDO (the effect back with its id), PASTE: a copy - the effect is there already
            const uint32_t id4 = r.proc->song.mixer.slot (s4).fxId;   // (the copy pasted at 2)
            run (r, s4, "CUT EFFECT");
            r.proc->history.undo(); r.ed->refreshAll(); pump (2);
            run (r, prv::trackSlot (2, 0), "PASTE EFFECT");
            const uint32_t backAt4 = r.proc->song.mixer.slot (s4).fxId, pastedId = r.proc->song.mixer.slot (prv::trackSlot (2, 0)).fxId;
            const bool afterUndo = id4 != 0 && pastedId != 0 && pastedId != id4 && backAt4 == id4;
            const juce::String why = juce::String ("same number in the other song ") + (sameNumber ? "yes" : "NO") + "; moved " + (moved ? "yes" : "NO") + ", second paste a copy "
                                   + (second ? "yes" : "NO") + ", into the other song a new id, its orphan silent " + (otherNew ? "yes" : "NO") + " (control - the id-only rule would have moved it: " + (oldRuleWouldMove ? "yes" : "NO") + "), undo back " + (undoBack ? "yes" : "NO")
                                   + ", reopened: new id " + (reopenedNew ? "yes" : "NO") + ", after undo a copy " + (afterUndo ? "yes" : "NO")
                                   + " (" + juce::String ((int) id4) + " / " + juce::String ((int) backAt4) + " / " + juce::String ((int) pastedId) + ")";
            check (sameNumber && moved && second && otherNew && oldRuleWouldMove && undoBack && reopenedNew && afterUndo,
                   "CP8 review A: the FX clipboard keeps an effect's identity only within its own song (" + why + ")");
        }
        // CP8 review B: a target pointed at an effect now is bound to it at once - a modulation route and an automation lane made for a new
        // effect on a slot where a removed effect left its own: each bound to the new one and played; the removed one's kept and silent; then
        // a REPLACE: the new routes / lanes don't pass to the replacement
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            const int s0 = prv::trackSlot (0, 0);
            proc.withLock ([&]
            {
                prv::initFxSlot (proc.song.mixer.slot (s0), prv::FxType::Filter);
                prv::AutoLane l; l.target = s0; l.param = 3; l.points = { { 0.0f, 1.0f, 0.0f } }; proc.song.blocks[0].lanes.clear(); proc.song.blocks[0].lanes.push_back (l);
            });
            proc.updateMixerEffects();
            const uint32_t oldId = proc.song.mixer.slot (s0).fxId;
            for (auto& x : ed.mixer.slotMenuItems (s0)) if (x.name.startsWith ("REMOVE THE EFFECT")) { x.action(); break; }
            proc.withLock ([&] { prv::initFxSlot (proc.song.mixer.slot (s0), prv::FxType::Filter); });   // (a new filter, put in directly: no id yet)
            // a route made now (the MOD page) and a lane made now (the automation panel) - before any mixer update has bound anything
            auto& mp = ed.mixer.modPageView();
            prv::ModRoute route; route.target = s0; route.param = 1; route.amount = 0.5f; route.name = "TRACK 1 FILTER: CUTOFF";
            mp.addRoute (route);
            uint32_t routeId = 0; for (auto& md : proc.song.mixer.mods.mod) for (auto& rt : md.route) if (rt.valid() && rt.target == s0 && rt.param == 1) routeId = rt.fxId;
            auto& ap = ed.automation;
            ap.list = { { s0, 3, "TRACK 1 FILTER: MIX", "MIX" } }; ap.selRow = 0;
            auto& lane = ap.laneForEdit ("TEST", false);
            const uint32_t newId = proc.song.mixer.slot (s0).fxId;
            const bool bound = newId != 0 && newId != oldId && routeId == newId && lane.fxId == newId && proc.song.blocks[0].lanes.size() == 2
                               && prv::fxid::live (proc.song.mixer, s0, lane.fxId) && ! prv::fxid::live (proc.song.mixer, s0, proc.song.blocks[0].lanes[0].fxId);
            // REPLACE (another effect in the slot): neither the new route nor the new lane passes to it
            proc.withLock ([&] { prv::initFxSlot (proc.song.mixer.slot (s0), prv::FxType::Delay); proc.song.mixer.slot (s0).fxId = 0; });
            proc.updateMixerEffects();
            bool routeLive = false; for (auto& md : proc.song.mixer.mods.mod) for (auto& rt : md.route) if (rt.valid() && rt.target == s0 && rt.param == 1) routeLive = prv::fxid::live (proc.song.mixer, s0, rt.fxId);
            const bool notPassed = ! routeLive && ! prv::fxid::live (proc.song.mixer, s0, proc.song.blocks[0].lanes[1].fxId) && proc.song.mixer.slot (s0).fxId != newId;
            check (bound && notPassed, "CP8 review B: a route and a lane made for a new effect beside a removed one's kept lane: bound to the new effect at once and live, the "
                                       "removed one's silent; a REPLACE then passes neither on (" + juce::String ((int) oldId) + " / " + juce::String ((int) newId) + ")");
        }
        // CP8 review s3: how long identity work holds the audio lock in a large song (32 blocks x 40 lanes, every track insert filled, 32
        // modulators x 8 routes): ensure, a CUT + PASTE move, a REMOVE, the save's ensure - each hold measured by the lock's own timer
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            proc.withLock ([&]
            {
                auto& sg = proc.song;
                sg.blocks.resize (32);
                for (int t = 0; t < prv::kMixTracks; ++t) for (int k = 0; k < prv::kChannelInserts; ++k) prv::initFxSlot (sg.mixer.slot (prv::trackSlot (t, k)), prv::FxType::Filter);   // (stage 6: all 8)
                for (auto& b : sg.blocks) { b.lanes.clear(); for (int i = 0; i < 40; ++i) { prv::AutoLane l; l.target = prv::trackSlot (i % 16, i % 3); l.param = i % 6; l.points = { { 0.0f, 0.5f, 0.0f } }; b.lanes.push_back (l); } }
                for (int m = 0; m < prv::kMods; ++m) { prv::initModulator (sg.mixer.mods.mod[m], prv::ModSource::Lfo); for (int k = 0; k < prv::kModRoutes; ++k) sg.mixer.mods.mod[m].route[k] = { prv::trackSlot ((m + k) % 16, k % 3), k % 6, 0.3f, 0.5f, "X" }; }
            });
            proc.updateMixerEffects();
            juce::StringArray holds; double worst = 0;
            // (the lock records every hold longer than kHoldReportMs (0.5 ms) by where it was taken: an operation that adds none held it for
            // less; one that adds some held it at most as long as that holder's longest)
            auto timed = [&] (const juce::String& what, std::function<void()> fn)
            {
                std::map<std::pair<const char*, int>, int64_t> before;
                for (const auto& h : prv::Diagnostics::get().holders()) before[{ h.file, h.line }] = h.count;
                fn();
                double ms = 0; int longHolds = 0;
                for (const auto& h : prv::Diagnostics::get().holders())
                    if (h.count > before[{ h.file, h.line }]) { longHolds += (int) (h.count - before[{ h.file, h.line }]); ms = std::max (ms, h.maxMs); }
                worst = std::max (worst, ms);
                holds.add (what + (longHolds == 0 ? juce::String (" < 0.5 ms") : " " + juce::String (longHolds) + " over 0.5 ms, at most " + juce::String (ms, 2) + " ms"));
            };
            timed ("ensure", [&] { proc.withLock ([&] { prv::fxid::ensure (proc.song); }); });
            timed ("cut", [&] { for (auto& x : ed.mixer.slotMenuItems (prv::trackSlot (3, 1))) if (x.name.startsWith ("CUT EFFECT")) { x.action(); break; } });
            timed ("paste (move)", [&] { for (auto& x : ed.mixer.slotMenuItems (prv::trackSlot (3, 1))) if (x.name.startsWith ("PASTE EFFECT")) { x.action(); break; } });
            timed ("remove", [&] { for (auto& x : ed.mixer.slotMenuItems (prv::trackSlot (5, 0))) if (x.name.startsWith ("REMOVE THE EFFECT")) { x.action(); break; } });
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pw_locks_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)) + ".prv");
            timed ("save", [&] { ed.writeSongTo (f, false); ed.waitForSave(); ed.finishSaving(); });
            f.deleteFile();
            std::printf ("  (lock holds, Linux, measured not judged natively: %s)\n", holds.joinIntoString (", ").toRawUTF8());
            check (worst < 5.0, "CP8 review s3: identity work in a large song holds the audio lock briefly - worst " + juce::String (worst, 3) + " ms (" + holds.joinIntoString (", ")
                                + "); the budget here 5 ms on Linux - the native figures come from the next authorised build's profile");
        }
        // mixer stage 6 (CP7 review decision 3, CP10 review s2): 8 inserts on the strips - all 8 where they fit with a useful fader, else as many
        // as fit and "+n" (lit with how many hidden ones hold an effect), which opens all 8 on every strip and LESS folds; every key opens its
        // own slot and has the shared menu; A / M marks; the channel page 8, an instrument's 4; the GROUPS page's 8 the same way
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            ed.setSize (1440, 940);
            proc.withLock ([&]
            {
                auto& m = proc.song.mixer;
                prv::initFxSlot (m.ch[0].inserts[0], prv::FxType::Compressor);
                prv::initFxSlot (m.ch[0].inserts[6], prv::FxType::MultiTap);
                prv::initFxSlot (m.ch[1].inserts[7], prv::FxType::Phaser);
                prv::initFxSlot (m.group[0].inserts[5], prv::FxType::Space);
                prv::initFxSlot (m.inst[0][3], prv::FxType::Drive);
                prv::AutoLane l; l.target = prv::trackSlot (0, 6); l.param = 1; l.points = { { 0.0f, 0.5f, 0.0f } };
                proc.song.blocks[0].lanes.push_back (l);
                prv::initModulator (m.mods.mod[0], prv::ModSource::Lfo);
                m.mods.mod[0].route[0] = { prv::trackSlot (1, 7), 0, 0.3f, 0.5f, "PHASER" };
            });
            proc.updateMixerEffects();
            ed.setView (PaulaProcessor::EditorState::View::Mixer); ed.mixer.setInsertsOpen (false); ed.mixer.refresh(); pump (5);
            auto inPage = [&] (juce::Component& c) { return c.isVisible() && ed.mixer.getLocalBounds().contains (ed.mixer.getLocalArea (&c, c.getLocalBounds())); };
            auto shownKeys = [&] (int strip) { int n = 0; for (auto* b : ed.mixer.stripInsertKeys (strip)) n += b->isVisible(); return n; };
            auto* more = ed.mixer.stripMoreKey (0);
            // (CP15 review s2) 1440 x 940: all 8 on every strip, no "+n"; the fold is only for less room - here A+ twice (px 4 at 1440 x 940)
            bool all8 = true;
            for (int st = 0; st < 19; ++st)
                if (ed.mixer.stripAt (st) != nullptr && ed.mixer.stripAt (st)->isVisible()) all8 = all8 && shownKeys (st) == 8 && ! ed.mixer.stripMoreKey (st)->isVisible();
            check (all8, "CP15 review s2: at 1440 x 940 every strip shows all 8 inserts and no +n key (strip 1 shows " + juce::String (shownKeys (0))
                         + ", row " + juce::String (ed.mixer.stripRowHeight (0)) + " px)");
            proc.editorState.uiZoom = 2; ed.resized(); ed.mixer.refresh(); pump (5);
            const int folded = shownKeys (0);
            const bool foldOk = folded >= 3 && folded < 8 && more != nullptr && inPage (*more) && more->getButtonText() == "+" + juce::String (8 - folded) + " (1)" && more->getToggleState();
            juce::String why; why << "1440 x 940 at A+ 2: " << folded << " shown, key '" << (more != nullptr ? more->getButtonText() : "?") << "'";
            if (more != nullptr) { more->triggerClick(); settle(); pump (3); }
            bool allOpen = true;
            for (int st = 0; st < 19; ++st) if (ed.mixer.stripInsertKeys (st).size() == 8) { int vis = 0; for (auto* b : ed.mixer.stripInsertKeys (st)) vis += b->isVisible() && inPage (*b); allOpen = allOpen && (st >= proc.song.numTracks && st < 16 ? true : vis == 8); }
            const auto keys0 = ed.mixer.stripInsertKeys (0), keys1 = ed.mixer.stripInsertKeys (1);
            const bool marks = keys0[6]->getProperties()["prvBadge"].toString() == "A" && keys1[7]->getProperties()["prvBadge"].toString() == "M"
                               && keys0[0]->getProperties()["prvBadge"].toString().isEmpty() && more != nullptr && more->getButtonText() == "LESS";
            why << "; open: all 8 on every strip " << (allOpen ? "yes" : "NO") << ", marks " << keys0[6]->getProperties()["prvBadge"].toString() << "/" << keys1[7]->getProperties()["prvBadge"].toString();
            // every key opens its own slot
            bool opens = true;
            for (int k = 0; k < 8; ++k)
            {
                ed.mixer.showStrips(); ed.mixer.setInsertsOpen (true); pump (2);
                auto* b = ed.mixer.stripInsertKeys (0)[(size_t) k];
                if (b->onClick) b->onClick(); else b->triggerClick();
                pump (2);
                opens = opens && ed.mixer.currentPage == prv::ui::MixerPage::Page::Effect && ed.mixer.fxSlot == prv::trackSlot (0, k);
            }
            ed.mixer.showStrips(); pump (2);
            bool menu = false;
            for (auto& it : ed.mixer.slotMenuItems (prv::trackSlot (0, 7))) menu = menu || it.name.startsWith ("DUPLICATE") || it.name.contains ("EFFECT") || it.name.contains ("PASTE");
            // the shared clipboard across the 8: CUT track 1's insert 7 (automated), PASTE into track 3's insert 8 - moved, its id and lane with it
            const uint32_t id7 = proc.song.mixer.slot (prv::trackSlot (0, 6)).fxId;
            auto runItem = [&] (int slot, const juce::String& start) { for (auto& it : ed.mixer.slotMenuItems (slot)) if (it.name.startsWith (start)) { it.action(); pump (2); return true; } return false; };
            const bool cutPaste = runItem (prv::trackSlot (0, 6), "CUT EFFECT") && runItem (prv::trackSlot (2, 7), "PASTE EFFECT")
                                  && proc.song.mixer.slot (prv::trackSlot (2, 7)).type == prv::FxType::MultiTap && proc.song.mixer.slot (prv::trackSlot (2, 7)).fxId == id7
                                  && proc.song.mixer.slot (prv::trackSlot (0, 6)).type == prv::FxType::None
                                  && proc.song.blocks[0].lanes.back().target == prv::trackSlot (2, 7) && proc.song.blocks[0].lanes.back().fxId == id7;
            proc.history.undo(); proc.history.undo(); ed.refreshAll(); pump (3);
            const bool undone = proc.song.mixer.slot (prv::trackSlot (0, 6)).type == prv::FxType::MultiTap && proc.song.blocks[0].lanes.back().target == prv::trackSlot (0, 6);
            why << "; CUT insert 7 -> PASTE track 3 insert 8: " << (cutPaste ? "moved with its lane" : "NO") << ", undone " << (undone ? "yes" : "NO");
            ed.setView (PaulaProcessor::EditorState::View::Mixer); ed.mixer.showStrips(); ed.mixer.setInsertsOpen (true); pump (3);
            if (more != nullptr) { more->triggerClick(); settle(); pump (3); }
            const bool lessOk = shownKeys (0) == folded;
            proc.editorState.uiZoom = 0; ed.resized(); ed.mixer.refresh(); pump (3);   // (back to the usual size)
            // a taller window: all 8 fit - no "+n"
            ed.setSize (1440, 1500); ed.mixer.resized(); pump (5);
            const bool tallAll = shownKeys (0) == 8 && ! more->isVisible();
            why << "; at 1440 x 1500: " << shownKeys (0) << " shown";
            ed.setSize (1440, 940); pump (5);
            // the channel page: 8 keys in the page (a retro skin's - under POLAR the channel page is the EQ only since the owner testing
            // corrections, item 12: none there, the EQ instead); an instrument's: 4
            ed.setSkin (0); pump (3);
            ed.mixer.openChannel (0); pump (3);
            bool ch8 = true; for (int k = 0; k < 8; ++k) ch8 = ch8 && inPage (ed.mixer.channelInsertKey (k));
            ch8 = ch8 && ed.mixer.channelInsertKey (6).getProperties()["prvBadge"].toString() == "A" && ed.mixer.channelInsertKey (6).getButtonText().contains ("MULTI");
            ed.setSkin (22); pump (3);
            ed.mixer.openChannel (0); pump (3);
            bool eqOnly = ed.mixer.trackEqOnly() && ed.mixer.eqGraph.isVisible();
            for (int k = 0; k < 8; ++k) eqOnly = eqOnly && ! ed.mixer.channelInsertKey (k).isVisible();
            ch8 = ch8 && eqOnly;
            ed.mixer.openInstrumentFx (0, 3); pump (3);
            const bool ins4 = ed.mixer.fxSlot == prv::instrumentSlot (0, 3);
            why << "; channel page 8 keys " << (ch8 ? "yes" : "NO") << " (" << ed.mixer.channelInsertColumns() << " column(s)), instrument insert 4 " << (ins4 ? "opens" : "NO");
            // the instrument row (PARAMS): 4 keys, the 4th opens its slot
            ed.setView (PaulaProcessor::EditorState::View::Pattern); pump (3);
            auto& row = ed.params.effectsRow();
            row.refresh(); pump (2);
            int opened = -1; auto keep = row.onOpen; row.onOpen = [&opened] (int sl) { opened = sl; };
            row.slotButton (3).triggerClick(); settle(); pump (2);
            row.onOpen = keep;
            const bool row4 = opened == prv::instrumentSlot (proc.editorState.instrument, 3) && row.slotButton (3).getButtonText().startsWith ("4 ");
            // the GROUPS page: as many as fit and "+n"; open, all 8 in the page; a click opens the group's slot on the mixer's effect page
            ed.setView (PaulaProcessor::EditorState::View::Mixer); pump (3);
            ed.openGroupsPage(); pump (3);   // (the GROUPS page itself - POLAR's GROUPS key shows the GROUPS view now: owner testing corrections)
            auto& gp = ed.getGroups();
            gp.showAllInserts (false); pump (2);
            const auto s0 = gp.stripRect (0);
            const bool gFold = s0.shown < 8 && ! s0.more.isEmpty() && gp.getLocalBounds().toFloat().contains (s0.more) && ! s0.fader.isEmpty() && s0.fader.getHeight() > 100;
            gp.showAllInserts (true); pump (2);
            const auto s1 = gp.stripRect (0);
            bool gAll = true; for (int k = 0; k < 8; ++k) gAll = gAll && ! s1.ins[k].isEmpty() && gp.getLocalBounds().toFloat().contains (s1.ins[k]);
            gp.mouseDown (mouseAt (gp, s1.ins[5].getCentre())); gp.mouseUp (mouseAt (gp, s1.ins[5].getCentre())); pump (3);
            const bool gOpens = ! gp.isOpen() && ed.mixer.currentPage == prv::ui::MixerPage::Page::Effect && ed.mixer.fxSlot == prv::groupSlot (0, 5);
            why << "; GROUPS: folded " << s0.shown << " + key, fader " << (int) s0.fader.getHeight() << " px, open all 8 " << (gAll ? "yes" : "NO") << ", a click opens group 1 insert 6 " << (gOpens ? "yes" : "NO");
            check (foldOk && allOpen && marks && opens && menu && cutPaste && undone && lessOk && tallAll && ch8 && ins4 && row4 && gFold && gAll && gOpens,
                   "mixer stage 6: 8 inserts - the strips fold to what fits with '+n' (lit: hidden effects), open all 8 together and fold back; each of the 8 keys opens its "
                   "slot; the shared menu, CUT / PASTE across them (id and lane move, one undo each); A / M marks; all 8 in a tall window; the channel page's 8, an instrument's 4th; the instrument row's 4; the GROUPS page the same (" + why + ")");
        }
        // mixer stage 9: MUTE and SOLO through groups from the views - the GROUPS page's SOLO hears the tracks reaching the group (nested too),
        // the mixer's S is exclusive and CMD adds, a MUTE comes back after SOLO; stages 10 / 11: the pattern's track meters and the mixer's
        // strips read the same shared meters
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            ed.setSize (1440, 940);
            proc.withLock ([&]
            {
                auto& m = proc.song.mixer;
                prv::mixroute::setTrackDest (m, 0, 1); prv::mixroute::setTrackDest (m, 2, 2); prv::mixroute::setGroupDest (m, 1, 1);
            });
            const int nt = proc.song.numTracks;
            auto heardSet = [&] { juce::String h; for (int t = 0; t < nt; ++t) if (! proc.player.mute[t].load()) h << (t + 1) << " "; return h.trim(); };
            ed.setView (PaulaProcessor::EditorState::View::Mixer); pump (3);
            ed.openGroupsPage(); pump (3);   // (the GROUPS page itself - POLAR's GROUPS key shows the GROUPS view now: owner testing corrections)
            auto& gp = ed.getGroups();
            const auto st = gp.stripRect (0);
            gp.mouseDown (mouseAt (gp, st.solo.getCentre())); gp.mouseUp (mouseAt (gp, st.solo.getCentre())); pump (2);
            const juce::String g1 = heardSet();   // (tracks 1 and 3: 3 through G2 into G1)
            gp.mouseDown (mouseAt (gp, st.solo.getCentre())); gp.mouseUp (mouseAt (gp, st.solo.getCentre())); pump (2);
            const juce::String none = heardSet();
            gp.close(); pump (2);
            // the mixer: MUTE track 2, S track 4 (exclusive), S track 4 again: track 2's MUTE back
            ed.mixer.toggleMute (1); ed.mixer.toggleSolo (3); const juce::String solo4 = heardSet();
            ed.mixer.toggleSolo (3); const juce::String back = heardSet();
            ed.mixer.toggleMute (1);
            const bool mixOk = g1 == "1 3" && none.contains ("1 2 3 4") && solo4 == "4" && back.startsWith ("1 3 4") && ! back.contains ("2 ");
            // stages 10 / 11: the pattern's track meter and the mixer strip read the same shared meters (one point per channel)
            proc.withLock ([&] { proc.player.playSong (0, 0); });
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            for (int k = 0; k < 60; ++k) { buf.clear(); proc.processBlock (buf, midi); }
            int64_t a = 0, b = 0;
            const auto ma = proc.heardMeters (a), mb = proc.heardMeters (b);   // (two views, each from the start: the same values)
            bool same = true; for (int t = 0; t < nt; ++t) same = same && ma.track[t] == mb.track[t];
            float loud = 0; for (int t = 0; t < nt; ++t) loud = std::max (loud, ma.track[t]);
            proc.withLock ([&] { proc.player.stop(); });
            check (mixOk && same && loud > 0.0f,
                   "mixer stage 9: GROUPS SOLO hears the tracks reaching the group (G1: tracks '" + g1 + "', nested 3 included), again: all ('" + none + "'); mixer S exclusive ('"
                   + solo4 + "'), the MUTE back after it ('" + back + "'); stages 10 / 11: every view's track meters from the one shared, heard source (loudest " + juce::String (loud, 3) + ")");
        }
        // D16 STUDIO / PERFORMANCE: PERFORMANCE plays the keys DIRECT and, only when chosen, takes effects later than 5 ms out (by identity:
        // another effect put in that slot stays in), dropping the compensation; leaving puts everything back as it was. DIAGNOSTIC shows the
        // mode, the playing latency, a buffer for playing, each group's latency and what's uncompensated
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            struct LateFxUi : prv::Effect
            {
                int lat; prv::DelayLine d; explicit LateFxUi (int l) : lat (l) { d.setMax (8192); }
                void prepare (double) override {} void reset() override {}
                void process (float* L, float* R, int n, const float*, double) override { d.process (L, R, n, lat); }
                int latency() const override { return lat; }
            };
            auto keepFactory = proc.player.mixer().pluginFactory;
            proc.player.mixer().pluginFactory = [] (int, const prv::FxSlot& s, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<LateFxUi> (s.pluginKey == "late" ? 2400 : 10); };
            const int slot = prv::trackSlot (0, 4);
            proc.withLock ([&]
            {
                auto& sl = proc.song.mixer.slot (slot); sl.type = prv::FxType::Plugin; sl.pluginKey = "late"; sl.pluginName = "LATE ONE";
                prv::mixroute::setTrackDest (proc.song.mixer, 1, 1);
                auto& gs = proc.song.mixer.group[0].inserts[2]; gs.type = prv::FxType::Plugin; gs.pluginKey = "short"; gs.pluginName = "SHORT";
            });
            proc.updateMixerEffects();
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            auto run = [&] { for (int k = 0; k < 4; ++k) { buf.clear(); proc.processBlock (buf, midi); } };
            run();
            const bool directBefore = proc.player.directAudition.load();
            const int studioLat = proc.player.latencySamples(), studioPlay = proc.playingLatencySamples();
            const auto slow = proc.highLatencySlots();
            ed.setLatencyMode (true, true); run();
            const bool perfOk = proc.performing() && proc.player.directAudition.load() && proc.player.mixer().performanceSkipped (slot) && proc.player.latencySamples() < studioLat
                                && proc.playingLatencySamples() < studioPlay;
            const int perfLat = proc.player.latencySamples();
            // another effect into that slot (a new identity): never taken out
            proc.withLock ([&] { auto& sl = proc.song.mixer.slot (slot); sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "short"; sl.pluginName = "OTHER"; });
            proc.updateMixerEffects(); run();
            const bool identity = ! proc.player.mixer().performanceSkipped (slot);
            proc.history.undo(); proc.withLock ([&] { auto& sl = proc.song.mixer.slot (slot); sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "late"; sl.pluginName = "LATE ONE"; });
            proc.updateMixerEffects(); run();
            // DIAGNOSTIC while performing
            const auto lines = prv::ui::timingReport (proc);
            auto has = [&] (const juce::String& label, const juce::String& in) { for (const auto& l : lines) if (l.label.contains (label) && l.value.contains (in)) return true; return false; };
            const bool diag = has ("MODE", "PERFORMANCE") && has ("PLAYING LATENCY", "SAMPLES") && has ("BUFFER FOR PLAYING", "") && has ("GROUP 1", "ITS OWN") && has ("UNCOMPENSATED", "NONE")
                              && has ("INPUT LATENCY", "");
            // leaving: everything back
            ed.setLatencyMode (false, false); run();
            const bool back = ! proc.performing() && proc.player.directAudition.load() == directBefore && ! proc.player.mixer().performanceSkipped (slot) && proc.player.latencySamples() == studioLat;
            // PERFORMANCE keeping the effects (no consent to take them out): only the keys change
            ed.setLatencyMode (true, false); run();
            const bool kept = proc.performing() && ! proc.player.mixer().performanceSkipped (slot) && proc.player.latencySamples() == studioLat;
            ed.setLatencyMode (false, false); run();
            proc.player.mixer().pluginFactory = keepFactory;
            juce::String why; why << "studio " << studioLat << " (playing " << studioPlay << "), slow effects " << (int) slow.size() << ", performing " << perfLat << ", identity kept " << (identity ? "yes" : "NO")
                                  << ", DIAGNOSTIC " << (diag ? "yes" : "NO") << ", back " << (back ? "yes" : "NO") << ", kept without consent " << (kept ? "yes" : "NO");
            check (slow.size() == 1 && perfOk && identity && diag && back && kept,
                   "D16: STUDIO / PERFORMANCE - keys DIRECT, effects later than 5 ms out only when chosen (by identity), the compensation drops; leaving restores everything; DIAGNOSTIC: mode, "
                   "playing latency, buffer, groups, uncompensated, the input (" + why + ")");
        }
        // item 11 (POLAR): the mixer's track name is the pattern's; a double-click on it types the name (not EQ), both show it at once
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            ed.setView (PaulaProcessor::EditorState::View::Mixer); pump (5);
            auto shownIn = [] (juce::Component& c, juce::Component& top) { for (auto* p = &c; p != nullptr && p != &top; p = p->getParentComponent()) if (! p->isVisible()) return false; return true; };
            auto findKey = [&] (const juce::String& text) -> prv::ui::PixButton*
            {
                std::function<prv::ui::PixButton* (juce::Component&)> walk = [&] (juce::Component& c) -> prv::ui::PixButton*
                {
                    if (auto* b = dynamic_cast<prv::ui::PixButton*> (&c); b != nullptr && shownIn (*b, ed) && b->getButtonText() == text) return b;
                    for (auto* ch : c.getChildren()) if (auto* f = walk (*ch)) return f;
                    return nullptr;
                };
                return walk (ed.mixer);
            };
            auto* key = findKey ("TRK 2");
            const auto viewBefore = proc.editorState.view;
            bool typed = false, shown = false, header = false, single = false;
            juce::String why;
            if (key != nullptr && key->onDoubleClick)
            {
                key->triggerClick(); settle(); pump (3);
                single = proc.editorState.track == 1 && proc.editorState.view == viewBefore && ed.mixer.currentPage != prv::ui::MixerPage::Page::Channel;
                key->onDoubleClick(); pump (3);
                juce::TextEditor* box = nullptr;
                for (auto* p = key->getParentComponent(); p != nullptr && box == nullptr; p = nullptr)
                    for (auto* ch : p->getChildren()) if (auto* t = dynamic_cast<juce::TextEditor*> (ch)) box = t;
                if (box != nullptr) { box->setText ("ROLLERS", false); box->onReturnKey(); pump (3); typed = proc.song.trackNames[1] == "ROLLERS"; }
                shown = findKey ("ROLLERS") != nullptr;
                header = proc.song.trackNames[1] == "ROLLERS";
                proc.history.undo(); ed.refreshAll(); pump (3);
                why << "box " << (box != nullptr ? "opened" : "MISSING") << ", undo -> '" << juce::String (proc.song.trackNames[1]) << "'";
            }
            else
            {
                why << (key == nullptr ? "no TRK 2 key" : "no double-click") << "; keys:";
                std::function<void (juce::Component&)> list = [&] (juce::Component& c) { if (auto* b = dynamic_cast<prv::ui::PixButton*> (&c); b != nullptr && shownIn (*b, ed)) why << " '" << b->getButtonText() << "'"; for (auto* ch : c.getChildren()) list (*ch); };
                list (ed.mixer);
            }
            // the arranger: its block previews' lanes are the tracks - over track 2's lane, the tooltip names it as the mixer and pattern do
            proc.withLock ([&] { proc.song.trackNames[1] = "ROLLERS"; });
            ed.setView (PaulaProcessor::EditorState::View::Arrange); ed.refreshAll(); pump (5);
            juce::Image aimg = ed.arrange.createComponentSnapshot (ed.arrange.getLocalBounds(), true, 1.0f);   // (paints: the previews' places)
            juce::String laneTip;
            for (const auto& [blk, rr] : ed.arrange.previewRects) { const float lh = rr.getHeight() / (float) proc.song.numTracks; laneTip = ed.arrange.laneTip ({ rr.getCentreX(), rr.getY() + lh * 1.5f }); break; }
            const bool arranger = laneTip.startsWith ("TRACK 2: ROLLERS - BLOCK ");
            proc.withLock ([&] { proc.song.trackNames[1].clear(); });
            why << "; arranger '" << laneTip << "'";
            check (single && typed && shown && header && arranger && proc.song.trackNames[1].empty(),
                   "item 11: POLAR mixer - a click on TRK 2 picks track 2 (no EQ page); a double-click types its name there; the strip and the song's (the pattern's) "
                   "name are one; one undo; the arranger's lane for track 2 names it too (" + why + ")");
            Rig m (21);
            m.ed->setView (PaulaProcessor::EditorState::View::Mixer); pump (5);
            prv::ui::PixButton* mkey = nullptr;
            std::function<void (juce::Component&)> walkM = [&] (juce::Component& c)
            {
                if (auto* b = dynamic_cast<prv::ui::PixButton*> (&c); b != nullptr && mkey == nullptr && shownIn (*b, *m.ed) && b->getButtonText() == "TRK 2") mkey = b;
                for (auto* ch : c.getChildren()) walkM (*ch);
            };
            walkM (m.ed->mixer);
            if (mkey != nullptr) { mkey->triggerClick(); settle(); pump (3); if (mkey->onDoubleClick) mkey->onDoubleClick(); pump (3); }
            bool mBox = false;
            if (mkey != nullptr) for (auto* ch : mkey->getParentComponent()->getChildren()) mBox = mBox || dynamic_cast<juce::TextEditor*> (ch) != nullptr;
            check (mkey != nullptr && m.ed->mixer.currentPage == prv::ui::MixerPage::Page::Channel && m.ed->mixer.chTrack == 1 && ! mBox,
                   "item 11: MUTATOR's TRK 2 key opens its channel as before; a double-click types nothing");
        }
        // items 5 + 36: one FX-slot menu everywhere (strips, channel inserts, effect tabs, an instrument's FX row) - one clipboard, one undo per
        // change; REMOVE never touches the slot's automation / modulation, which have their own lines
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc; auto& mx = ed.mixer;
            const int slot = prv::trackSlot (0, 0), next = prv::trackSlot (0, 1), ins = prv::instrumentSlot (0, 0);
            proc.withLock ([&]
            {
                prv::initFxSlot (proc.song.mixer.slot (slot), prv::FxType::Reverb);
                prv::AutoLane l; l.target = slot; l.param = 0; l.points.push_back ({ 0.0f, 0.5f }); proc.song.blocks[0].lanes.push_back (l);
                proc.song.mixer.mods.mod[0].source = prv::ModSource::Lfo; proc.song.mixer.mods.mod[0].route[0].target = slot; proc.song.mixer.mods.mod[0].route[0].param = 1;
            });
            proc.updateMixerEffects(); ed.refreshAll(); pump (3);
            juce::String said; mx.onStatus = [&said] (const juce::String& m) { said = m; };
            auto names = [&] (const std::vector<prv::ui::MenuItem>& it) { juce::StringArray a; for (auto& x : it) a.add (x.name); return a; };
            auto run = [&] (int sl, const juce::String& startsWith)
            {
                for (auto& x : mx.slotMenuItems (sl)) if (x.name.startsWith (startsWith)) { x.action(); pump (2); return true; }
                return false;
            };
            const auto list = names (mx.slotMenuItems (slot));
            const bool hasAll = list.contains ("OPEN") && list.contains ("REPLACE...") && list.contains ("BYPASS ON") && list.contains ("COPY EFFECT") && list.contains ("CUT EFFECT")
                                && list.contains ("DUPLICATE TO THE NEXT FREE SLOT") && list.contains ("RESET ITS SETTINGS") && list.contains ("PRESETS (SAVE / LOAD)...")
                                && list.contains ("MODULATION...") && list.contains ("CLEAR ITS AUTOMATION (1 LANE) - THE EFFECT STAYS")
                                && list.contains ("CLEAR ITS MODULATION (1 ROUTE) - THE EFFECT STAYS") && list.contains ("REMOVE THE EFFECT (EMPTY SLOT)");
            // the clipboard: empty - nothing pasted, said so; copied on a strip, pasted into an instrument's own slot (the FX row's menu)
            prv::ui::fxSlotClipHeld() = false;
            run (ins, "PASTE EFFECT"); const bool emptyPaste = proc.song.mixer.slot (ins).type == prv::FxType::None && said.contains ("NOTHING COPIED");
            run (slot, "COPY EFFECT");
            juce::String rowSaid;
            prv::ui::FxSlotMenuHooks h; h.status = [&rowSaid] (const juce::String& m) { rowSaid = m; };
            for (auto& x : prv::ui::fxSlotMenuItems (proc, ins, "INSTRUMENT 01 FX 1", h)) if (x.name.startsWith ("PASTE EFFECT")) x.action();
            const bool shared = proc.song.mixer.slot (ins).type == prv::FxType::Reverb;
            run (slot, "DUPLICATE"); const bool dup = proc.song.mixer.slot (next).type == prv::FxType::Reverb;
            // reset: a setting moved comes back to its default
            const float def = proc.song.mixer.slot (slot).p[0];
            proc.withLock ([&] { proc.song.mixer.slot (slot).p[0] = def > 0.5f ? 0.05f : 0.95f; });
            run (slot, "RESET ITS SETTINGS"); const bool reset = std::abs (proc.song.mixer.slot (slot).p[0] - def) < 1e-6f;
            // remove: the slot empties, the lane and the route stay; one undo brings the effect back
            run (slot, "REMOVE THE EFFECT");
            // (mixer stage 1: they stay as the removed effect's - counted as what it left on the slot, none as the empty slot's own)
            const bool removed = proc.song.mixer.slot (slot).type == prv::FxType::None && prv::ui::fxSlotRefs (proc.song, slot, true).lanes == 1 && prv::ui::fxSlotRefs (proc.song, slot, true).routes == 1
                                 && prv::ui::fxSlotRefs (proc.song, slot).total() == 0 && said.contains ("STAY");
            proc.history.undo(); ed.refreshAll(); pump (2);
            const bool back = proc.song.mixer.slot (slot).type == prv::FxType::Reverb;
            // its automation, then its modulation: the effect stays
            run (slot, "CLEAR ITS AUTOMATION"); const bool autoGone = prv::ui::fxSlotRefs (proc.song, slot).lanes == 0 && proc.song.mixer.slot (slot).type == prv::FxType::Reverb;
            proc.history.undo(); const bool autoBack = prv::ui::fxSlotRefs (proc.song, slot).lanes == 1;
            run (slot, "CLEAR ITS MODULATION"); const bool modGone = prv::ui::fxSlotRefs (proc.song, slot).routes == 0 && proc.song.mixer.slot (slot).type == prv::FxType::Reverb;
            // a plug-in slot (not on this computer): its own wording; removed, empty
            proc.withLock ([&] { auto& p = proc.song.mixer.slot (next); p = prv::FxSlot {}; p.type = prv::FxType::Plugin; p.pluginKey = "VST3-/tmp/none.vst3-1"; p.pluginName = "NOWHERE"; });
            proc.updateMixerEffects();
            const auto plist = names (mx.slotMenuItems (next));
            run (next, "REMOVE THE PLUG-IN"); const bool plugOut = plist.contains ("REMOVE THE PLUG-IN (EMPTY SLOT)") && ! plist.contains ("RESET ITS SETTINGS") && proc.song.mixer.slot (next).type == prv::FxType::None;
            // the channel page's inserts and the effect tabs have the menu too
            const bool wired = mx.chInsert[0].onRightClick != nullptr && mx.fxTabBtn[0].onRightClick != nullptr;
            check (hasAll && emptyPaste && shared && dup && reset && removed && back && autoGone && autoBack && modGone && plugOut && wired,
                   "items 5 + 36: the FX-slot menu - OPEN, REPLACE, BYPASS, COPY / CUT / PASTE (one clipboard, a strip's effect pasted into an instrument's slot; "
                   "nothing copied: said), DUPLICATE, RESET, PRESETS, MODULATION, CLEAR ITS AUTOMATION / MODULATION (the effect stays), REMOVE (the lanes and routes "
                   "stay; one undo); a plug-in's own wording; the channel inserts and effect tabs wired (" + list.joinIntoString (" | ") + "; " + said + ")");
        }
        // CP7 review decision 1 (mixer stage 1): effect identities through the FX-slot menu - CUT + PASTE moves the effect with its lane and
        // route; a second paste is a copy (its own id, no automation); REMOVE keeps them for the effect (UNDO brings both back); a new effect
        // in that slot never gets them (they are listed as left over, CLEAR offered); undo / redo; saved as v43 with FXID and reopened the same
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc; auto& mx = ed.mixer;
            const int a = prv::trackSlot (0, 0), b = prv::trackSlot (0, 2), c = prv::trackSlot (0, 1);
            proc.withLock ([&]
            {
                prv::initFxSlot (proc.song.mixer.slot (a), prv::FxType::Reverb);
                prv::AutoLane l; l.target = a; l.param = 0; l.points.push_back ({ 0.0f, 0.5f }); proc.song.blocks[0].lanes.push_back (l);
                proc.song.mixer.mods.mod[0].source = prv::ModSource::Lfo; proc.song.mixer.mods.mod[0].route[0].target = a; proc.song.mixer.mods.mod[0].route[0].param = 1;
            });
            proc.updateMixerEffects(); ed.refreshAll(); pump (3);
            juce::String said; mx.onStatus = [&said] (const juce::String& m) { said = m; };
            auto run = [&] (int sl, const juce::String& startsWith)
            {
                for (auto& x : mx.slotMenuItems (sl)) if (x.name.startsWith (startsWith)) { x.action(); pump (2); return true; }
                return false;
            };
            auto lane = [&]() -> const prv::AutoLane& { return proc.song.blocks[0].lanes[0]; };
            auto route = [&]() -> const prv::ModRoute& { return proc.song.mixer.mods.mod[0].route[0]; };
            const uint32_t id = proc.song.mixer.slot (a).fxId;
            const bool bound = id == prv::fxid::legacy (a) && lane().fxId == id && route().fxId == id;
            // move
            run (a, "CUT EFFECT"); run (b, "PASTE EFFECT");
            const bool movedOk = proc.song.mixer.slot (b).fxId == id && proc.song.mixer.slot (a).type == prv::FxType::None && lane().target == b && route().target == b
                                 && said.contains ("CAME WITH IT") && prv::ui::fxSlotRefs (proc.song, b).total() == 2;
            // undo the paste, then the cut: back in slot a with its lane and route; redo both: moved again
            proc.history.undo(); proc.history.undo(); proc.updateMixerEffects(); ed.refreshAll(); pump (2);
            const bool undone = proc.song.mixer.slot (a).fxId == id && lane().target == a && route().target == a && prv::fxid::live (proc.song.mixer, a, lane().fxId);
            proc.history.redo(); proc.history.redo(); proc.updateMixerEffects(); ed.refreshAll(); pump (2);
            const bool redone = proc.song.mixer.slot (b).fxId == id && lane().target == b && route().target == b;
            // the clipboard pasted again: a copy - its own id, and the automation stays with the original
            run (c, "PASTE EFFECT");
            const bool copyOk = proc.song.mixer.slot (c).type == prv::FxType::Reverb && proc.song.mixer.slot (c).fxId != id && proc.song.mixer.slot (c).fxId != 0
                                && lane().target == b && prv::ui::fxSlotRefs (proc.song, c).total() == 0 && ! said.contains ("CAME WITH IT");
            std::vector<prv::FxType> before; for (int i = 0; i < prv::kTotalSlots; ++i) before.push_back (proc.song.mixer.slot (i).type);
            run (c, "DUPLICATE");
            int dupSlot = -1; for (int i = 0; i < prv::kTotalSlots; ++i) if (before[(size_t) i] == prv::FxType::None && proc.song.mixer.slot (i).type == prv::FxType::Reverb) dupSlot = i;
            const bool dupOk = dupSlot >= 0 && proc.song.mixer.slot (dupSlot).type == prv::FxType::Reverb && proc.song.mixer.slot (dupSlot).fxId != proc.song.mixer.slot (c).fxId
                               && proc.song.mixer.slot (dupSlot).fxId != id;
            // remove the moved effect: its lane and route stay as its own; a new reverb put in that slot never gets them
            run (b, "REMOVE THE EFFECT");
            const bool removedOk = proc.song.mixer.slot (b).type == prv::FxType::None && prv::ui::fxSlotRefs (proc.song, b, true).total() == 2 && said.contains ("NEVER GIVEN");
            proc.history.wholeSong ("TEST: A NEW REVERB");
            proc.withLock ([&] { prv::initFxSlot (proc.song.mixer.slot (b), prv::FxType::Reverb); });
            proc.updateMixerEffects(); ed.refreshAll(); pump (2);
            const uint32_t newId = proc.song.mixer.slot (b).fxId;
            juce::StringArray menu; for (auto& x : mx.slotMenuItems (b)) menu.add (x.name);
            const bool notGiven = newId != 0 && newId != id && ! prv::fxid::live (proc.song.mixer, b, lane().fxId) && prv::ui::fxSlotRefs (proc.song, b).total() == 0
                                  && menu.contains ("CLEAR WHAT A REMOVED EFFECT LEFT HERE (2) - NOT PLAYED") && ! menu.joinIntoString ("|").contains ("CLEAR ITS AUTOMATION");
            // saved and reopened: v43 (FXID), the same ids; the left-over lane still not played
            const auto dir = juce::File::createTempFile ("fxid"); dir.createDirectory();
            const auto f = dir.getChildFile ("fxid.prv");
            ed.writeSongTo (f, false); ed.waitForSave(); ed.finishSaving(); pump (5);
            const int v = prv::songFileVersion (f);
            const bool reopened = ed.loadSongFrom (f); pump (5); ed.refreshAll();
            const bool sameIds = reopened && v == 43 && proc.song.mixer.slot (b).fxId == newId && proc.song.mixer.slot (c).type == prv::FxType::Reverb
                                 && lane().fxId == id && lane().target == b && ! prv::fxid::live (proc.song.mixer, b, lane().fxId);
            // undo the new reverb and the removal (in the song before reopening): its lane plays again
            run (b, "CLEAR WHAT A REMOVED EFFECT LEFT HERE");
            const bool cleared = proc.song.blocks[0].lanes.empty() && route().target < 0 && proc.song.mixer.slot (b).type == prv::FxType::Reverb;
            proc.history.undo(); proc.updateMixerEffects();
            const bool clearUndone = proc.song.blocks[0].lanes.size() == 1 && lane().fxId == id;
            dir.deleteRecursively();
            check (bound && movedOk && undone && redone && copyOk && dupOk && removedOk && notGiven && sameIds && cleared && clearUndone,
                   "CP7 review decision 1: effect ids - CUT + PASTE moves the effect with its lane and route (said); undo / redo; a second paste and DUPLICATE are "
                   "copies (own ids, no automation); REMOVE keeps them as the effect's; a new effect there never gets them (left over, CLEAR offered, undoable); "
                   "saved v" + juce::String (v) + " (FXID) and reopened the same (" + juce::String ((int) bound) + juce::String ((int) movedOk) + juce::String ((int) undone)
                   + juce::String ((int) redone) + juce::String ((int) copyOk) + juce::String ((int) dupOk) + juce::String ((int) removedOk) + juce::String ((int) notGiven)
                   + juce::String ((int) sameIds) + juce::String ((int) cleared) + juce::String ((int) clearUndone) + "; " + said + ")");
        }
        // CP7 review decision 4 (mixer stages 3-5): the GROUPS page - opened from the mixer's GROUPS key and the command list; a track and a
        // nested group routed (one undo step each); a loop refused with the reason (nothing changed); rename, mute, PRE; the menu marks the
        // loop and the group itself; saved v43 (ROUT) and reopened the same; undo back to no routing writes the song as before
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            ed.setView (PaulaEditor::View::Mixer); pump (5);
            const bool keyShown = ed.getMixer().groupsBtn.isVisible() && ed.getMixer().groupsBtn.getWidth() > 0;
            // (owner testing corrections 22 Dec 2026: under POLAR the key shows the mixer's GROUPS view - tested in productionWorkflow; the
            // page is opened here directly, its behaviour unchanged)
            ed.getMixer().groupsBtn.triggerClick(); settle();
            const bool viewShown = ed.getMixer().groupsViewShown();
            ed.getMixer().showGroupsView (false);
            ed.openGroupsPage(); settle();
            auto& gp = ed.getGroups();
            const bool opened = viewShown && gp.isOpen() && gp.getWidth() > 600;
            bool listed = false; for (auto& c : ed.paletteItems()) listed = listed || c.name.startsWith ("GROUPS:");
            const int before = proc.history.undoCount();
            const bool t1 = gp.setTrackDest (0, 1), t2 = gp.setTrackDest (1, 2), g2 = gp.setGroupDest (1, 1);
            const bool routedOk = t1 && t2 && g2 && proc.song.mixer.trackDest[0] == 1 && proc.song.mixer.trackDest[1] == 2 && proc.song.mixer.group[1].dest == 1
                                  && proc.history.undoCount() == before + 3;
            const bool loopRefused = ! gp.setGroupDest (0, 2) && proc.song.mixer.group[0].dest == 0 && gp.lastSaid().contains ("REFUSED") && gp.lastSaid().contains ("BACK INTO ITSELF")
                                     && proc.history.undoCount() == before + 3;
            const bool selfRefused = ! gp.setGroupDest (2, 3) && gp.lastSaid().contains ("ITSELF");
            const auto choices = gp.destChoices (0);
            const bool menuMarks = choices.size() == 9 && choices[1].second.contains ("THIS GROUP") && choices[2].second.contains ("WOULD LOOP");
            gp.rename (0, "drums"); gp.toggleMute (2); gp.togglePre (0, 0);
            const bool edits = proc.song.mixer.group[0].name == "DRUMS" && proc.song.mixer.group[2].mute && proc.song.mixer.group[0].sendPre[0];
            // drawn: the page paints without error with the routing (POLAR)
            juce::Image img (juce::Image::RGB, gp.getWidth(), gp.getHeight(), true); { juce::Graphics g (img); gp.paintEntireComponent (g, false); }
            const auto s0 = gp.stripRect (0);
            const bool laidOut = s0.fader.getHeight() > 80 && gp.trackKey (15).getBottom() <= (float) gp.getHeight();
            // saved and reopened
            const auto dir = juce::File::createTempFile ("groups"); dir.createDirectory();
            const auto f = dir.getChildFile ("groups.prv");
            ed.writeSongTo (f, false); ed.waitForSave(); ed.finishSaving(); pump (5);
            const int v = prv::songFileVersion (f);
            const auto keep = proc.song.mixer;
            const bool reopened = ed.loadSongFrom (f); pump (5);
            bool same = reopened && v == 43;
            for (int t = 0; t < prv::kMixTracks; ++t) same = same && proc.song.mixer.trackDest[t] == keep.trackDest[t];
            for (int g = 0; g < prv::kGroups; ++g) same = same && proc.song.mixer.group[g] == keep.group[g];
            // back to no routing: written as before (not v43 for routing)
            proc.withLock ([&] { for (auto& d : proc.song.mixer.trackDest) d = 0; for (auto& g : proc.song.mixer.group) g = prv::GroupStrip {}; });
            const auto f2 = dir.getChildFile ("plain.prv");
            ed.writeSongTo (f2, false); ed.waitForSave(); ed.finishSaving(); pump (5);
            const int v2 = prv::songFileVersion (f2);
            dir.deleteRecursively();
            gp.close();
            check (keyShown && opened && listed && routedOk && loopRefused && selfRefused && menuMarks && edits && laidOut && same && v2 < 43,
                   "CP7 review decision 4: the GROUPS page - mixer key and command list; a track and a nested group routed (one undo each); a loop and a group "
                   "into itself refused with the reason, nothing changed; the menu marks them; rename / mute / PRE; saved v" + juce::String (v) + " (ROUT) and "
                   "reopened the same; no routing again: v" + juce::String (v2) + " (" + juce::String ((int) keyShown) + juce::String ((int) opened) + juce::String ((int) listed)
                   + juce::String ((int) routedOk) + juce::String ((int) loopRefused) + juce::String ((int) selfRefused) + juce::String ((int) menuMarks) + juce::String ((int) edits)
                   + juce::String ((int) laidOut) + juce::String ((int) same) + "; " + gp.lastSaid() + ")");
        }
        // item 14 (POLAR): the EQ's frequency under the mouse - Hz, note and cents, the curve's gain - and the spectrum kept apart; the readout
        // inside the graph at both edges; MUTATOR: no readout
        {
            using EG = prv::ui::EqGraph;
            int c440 = 99, c1k = 99, cMid = 99, cLow = 99;
            const auto n440 = EG::noteOfHz (440.0, c440), n1k = EG::noteOfHz (1000.0, c1k), nC4 = EG::noteOfHz (261.6256, cMid), nA0 = EG::noteOfHz (27.5, cLow);
            int cHalf = 0; const auto nHalf = EG::noteOfHz (440.0 * std::pow (2.0, 0.5 / 12.0), cHalf);   // (exactly half a semitone up: A#4 -50)
            const bool notes = n440 == "A4" && c440 == 0 && n1k == "B5" && c1k == 21 && nC4 == "C4" && cMid == 0 && nA0 == "A0" && cLow == 0 && nHalf == "A#4" && cHalf == -50;
            bool polarOk = false, mutOk = false; juce::String why;
            for (int skin : { 22, 21 })
            {
                Rig r (skin);
                auto& mx = r.ed->mixer; auto& proc = *r.proc;
                proc.withLock ([&] { auto& b = proc.song.mixer.ch[0].eq.band[0]; b.used = b.on = true; b.type = prv::EqType::Bell; b.freq = 1000.0f; b.gain = 6.0f; b.q = 1.0f; });
                r.ed->setView (PaulaProcessor::EditorState::View::Mixer); mx.openChannel (0); pump (5);
                auto& eg = mx.eqGraphView();
                const float x1k = eg.hzToX (1000.0), y = eg.dbToY (-10.0);
                eg.mouseMove (mouseAt (eg, { x1k, y }));
                const auto txt = eg.hoverText (x1k);
                juce::Image img = eg.createComponentSnapshot (eg.getLocalBounds(), true, 1.0f);   // (paints: the readout's box)
                const auto boxMid = eg.hoverBox();
                eg.mouseMove (mouseAt (eg, { eg.hzToX (19000.0), eg.dbToY (12.0) }));
                img = eg.createComponentSnapshot (eg.getLocalBounds(), true, 1.0f);
                const auto boxRight = eg.hoverBox();
                eg.mouseMove (mouseAt (eg, { eg.hzToX (21.0), eg.dbToY (-18.0) }));
                img = eg.createComponentSnapshot (eg.getLocalBounds(), true, 1.0f);
                const auto boxLeft = eg.hoverBox();
                const auto inside = eg.getLocalBounds().toFloat();
                const bool hovering = eg.hoverPoint().x >= 0;
                eg.mouseExit (mouseAt (eg, { -5.0f, -5.0f }));
                const bool gone = eg.hoverPoint().x < 0;
                if (skin == 22)
                {
                    polarOk = txt.startsWith ("1.00 KHZ  B5 +21 CENTS   EQ +6.0 DB") && inside.contains (boxMid) && inside.contains (boxRight) && inside.contains (boxLeft)
                              && ! boxRight.isEmpty() && boxRight.getRight() <= eg.hzToX (19000.0) + 1.0f && hovering && gone;
                    why = "'" + txt + "'; boxes " + boxMid.toString() + " / " + boxRight.toString() + " / " + boxLeft.toString();
                }
                else mutOk = ! hovering;
            }
            check (notes && polarOk && mutOk, "item 14: POLAR's EQ - the mouse's frequency, its note and cents (A4 = 440 Hz; 1 kHz = B5 +21), the curve's gain there "
                                              "(the spectrum's level apart when it shows); the readout inside the graph at both edges; gone when the mouse leaves; "
                                              "MUTATOR: none (" + why + ")");
        }
        // item 37 (POLAR): while EDIT is on, the track being recorded has a red outline (flashing or steady - a setting); none when EDIT is
        // off, the track is out of view, or another skin
        {
            const bool flashWas = prv::ui::PatternEditor::recordFlash();
            Rig r (22);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pat = ed.pattern;
            st.editMode = false; st.track = 2; ed.refreshAll(); pump (3);
            const bool offNone = pat.recordOutlineRect().isEmpty();
            st.editMode = true; ed.refreshAll(); pump (3);
            const auto ro = pat.recordOutlineRect();
            const auto h3 = pat.headerRect (2);
            const bool onTrack = ! ro.isEmpty() && ro.contains (h3.getCentre()) && ! ro.contains (pat.headerRect (1).getCentre()) && ! ro.contains (pat.headerRect (3).getCentre())
                                 && ro.getBottom() > pat.getHeight() * 0.6f;
            // red along its top edge, between the corners (pixels)
            prv::ui::PatternEditor::setRecordFlash (false);
            auto img = pat.createComponentSnapshot (pat.getLocalBounds(), true, 1.0f);
            int red = 0;
            for (int x = (int) ro.getX() + 12; x < (int) ro.getRight() - 12; ++x)
                for (int y = (int) ro.getY() - 2; y <= (int) ro.getY() + 2; ++y)
                    if (const auto c = img.getPixelAt (x, y); c.getRed() > 170 && c.getRed() > c.getGreen() + 60 && c.getRed() > c.getBlue() + 40) { ++red; break; }
            const bool steady = pat.recordOutlineAlpha() == 1.0f;
            prv::ui::PatternEditor::setRecordFlash (true);
            float lo = 2, hi = -1;
            for (int k = 0; k < 40; ++k) { const float a = pat.recordOutlineAlpha(); lo = std::min (lo, a); hi = std::max (hi, a); juce::Thread::sleep (25); }
            const bool flashing = lo >= 0.399f && hi <= 1.0f && hi - lo > 0.3f;
            // the track out of view (16 tracks, the bank 1-8 shown, track 12 being recorded): no outline
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; });
            st.track = 11; ed.refreshAll(); ed.resized(); pump (3);
            const bool outOfView = pat.firstTrack() + pat.visibleTracks() <= 11 ? pat.recordOutlineRect().isEmpty() : ! pat.recordOutlineRect().isEmpty();
            Rig m (21);
            m.proc->editorState.editMode = true; m.ed->refreshAll(); pump (3);
            const bool mutNone = m.ed->pattern.recordOutlineRect().isEmpty();
            prv::ui::PatternEditor::setRecordFlash (flashWas);
            check (offNone && onTrack && red > (int) (ro.getWidth() * 0.5f) && steady && flashing && outOfView && mutNone,
                   "item 37: EDIT on - a red outline round the recorded track's header and column only (" + ro.toString() + ", " + juce::String (red)
                   + " red pixels along its top), steady or flashing (" + juce::String (lo, 2) + " - " + juce::String (hi, 2) + ") as set; EDIT off, out of view, MUTATOR: none");
        }
        // item 51 (POLAR, 16 CH): a long name of its own scrolls on the selected or hovered track (a pause, to its end, a pause), the others
        // show their start cut with ".."; names that fit and "TRACK n" as before; the header's tooltip has the whole name; MUTATOR: as before
        {
            Rig r (22, 2560, 1440);   // (wide enough for a cut name's first letters; at 1440 x 940 a 16 CH name row holds two or three)
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pat = ed.pattern;
            r.proc->withLock ([&]
            {
                auto& s = r.proc->song; s.numTracks = 16;
                s.trackNames[2] = "REESE BASSLINE DELUXE"; s.trackNames[5] = "AMBIENT PADS FOREVER"; s.trackNames[7] = "KICK";
            });
            st.track = 2; pat.setAllTracks (prv::ui::PatternEditor::kAll16Ch); ed.refreshAll(); ed.resized(); pump (5);
            const bool tight = pat.tightTracks() && pat.visibleTracks() == 16;
            const auto a = pat.shownTrackName (2, 0.5), b = pat.shownTrackName (2, 2.5), c = pat.shownTrackName (2, 60.0 + 0.2);
            const auto cut = pat.shownTrackName (5, 1.0), fits = pat.shownTrackName (7, 1.0), plain = pat.shownTrackName (9, 1.0);
            pat.mouseMove (mouseAt (pat, pat.headerRect (5).getCentre()));
            const auto hov = pat.shownTrackName (5, 2.5);
            const auto tip = pat.getTooltip();
            auto img = pat.createComponentSnapshot (pat.getLocalBounds(), true, 1.0f);
            const bool redraws = pat.marqueeShown;
            pat.mouseExit (mouseAt (pat, { -5.0f, -5.0f }));
            const bool hoverGone = pat.hoveredHeaderTrack() < 0 && pat.getTooltip().isEmpty();
            pat.setAllTracks (prv::ui::PatternEditor::kAllOff); ed.refreshAll(); ed.resized(); pump (3);
            const bool normalAsBefore = pat.shownTrackName (2, 2.5).text.isEmpty();
            Rig m (21);
            m.proc->withLock ([&] { m.proc->song.numTracks = 16; m.proc->song.trackNames[2] = "REESE BASSLINE DELUXE"; });
            m.proc->editorState.track = 2; m.ed->refreshAll(); pump (3);
            const bool mutNone = m.ed->pattern.shownTrackName (2, 2.5).text.isEmpty();
            // at 1440 x 940: a name row too narrow for two letters and ".." shows no cut name (the number above it does), as before
            Rig n (22);
            n.proc->withLock ([&] { n.proc->song.numTracks = 16; n.proc->song.trackNames[5] = "AMBIENT PADS FOREVER"; });
            n.proc->editorState.track = 2; n.ed->pattern.setAllTracks (prv::ui::PatternEditor::kAll16Ch); n.ed->refreshAll(); n.ed->resized(); pump (3);
            const auto narrow = n.ed->pattern.shownTrackName (5, 1.0);
            const bool narrowOk = narrow.text.isEmpty() || (narrow.cut && narrow.text.endsWith ("..") && narrow.text.length() >= 4);
            const juce::String why = "tight " + juce::String ((int) tight) + ", offsets " + juce::String (a.offset, 1) + " / " + juce::String (b.offset, 1) + " / " + juce::String (c.offset, 1)
                                   + ", cut '" + cut.text + "' (1440: '" + narrow.text + "'), hovered " + juce::String ((int) hov.scrolling) + " " + juce::String (hov.offset, 1) + ", tip '" + tip + "'";
            check (tight && a.scrolling && a.offset == 0.0f && b.offset > 0.0f && c.text == "REESE BASSLINE DELUXE" && cut.cut && cut.text.endsWith ("..") && ! cut.scrolling
                   && fits.text.isEmpty() && plain.text.isEmpty() && hov.scrolling && hov.offset > 0.0f && tip == "TRACK 6: AMBIENT PADS FOREVER" && redraws && hoverGone
                   && normalAsBefore && mutNone && narrowOk,
                   "item 51: 16 CH - the selected track's long name scrolls (pauses at its start), a hovered one too, the others cut with '..'; names that fit "
                   "and TRACK n as before; the tooltip has the whole name; the header redrawn only while one scrolls; other views and MUTATOR as before (" + why + ")");
        }
        // D16 DIAGNOSTIC: the timing and latency page - the scheduling and audible positions, the device's reported latency and its buffer
        // apart, the calibration, the delay compensation in total, the processing; read only (the song unchanged); CLOSE / Esc
        {
            Rig r (22);
            auto& ed = *r.ed; auto& proc = *r.proc;
            proc.deviceReportedLatency.store (256); proc.deviceBuffer.store (512); proc.deviceOutLatency.store (768); proc.visualOffsetMs.store (10);
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            proc.withLock ([&] { proc.player.playSong (0, 0); });
            for (int k = 0; k < 60; ++k) { buf.clear(); proc.processBlock (buf, midi); }
            const auto before = proc.history.changeId();
            ed.openTiming(); pump (3);
            auto& tp = ed.getTiming();
            juce::StringArray got;
            for (const auto& l : tp.shownLines()) got.add (l.section + " | " + l.label + " | " + l.value);
            auto has = [&] (const juce::String& a, const juce::String& b) { for (auto& x : got) if (x.contains (a) && x.contains (b)) return true; return false; };
            const bool lines = has ("SCHEDULING (THE ENGINE)", "POSITION 000") && has ("AUDIBLE (THE SCREEN)", "BLOCK") && has ("AUDIBLE BEHIND SCHEDULING", "COMPENSATION + DEVICE + CALIBRATION")
                               && has ("OUTPUT LATENCY IT REPORTS", "256 SAMPLES") && has ("BUFFER", "512 SAMPLES") && has ("USED FOR THE PLAY LINE", "768 SAMPLES")
                               && has ("VISUAL CALIBRATION", "10 MS") && has ("DELAY COMPENSATION | IN TOTAL", "SAMPLES") && has ("MISSED DEADLINES", "") && has ("LOAD", "AVERAGE")
                               // (CP12 review A) the transition capacity's figures
                               && has ("TRANSITIONS | CHANGES THAT WAITED (LINES / EFFECT SLOTS)", "0 / 0") && has ("TRANSITIONS | LONGEST WAIT", "MS")
                               && has ("TRANSITIONS | MODULATOR LINKS IGNORED", "0") && has ("TRANSITIONS | GROUP DELIVERIES CARRIED A BLOCK", "0");
            const bool shown = tp.isOpen() && tp.getBounds() == ed.pageComponent()->getBounds();
            tp.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
            const bool closed = ! tp.isOpen();
            proc.withLock ([&] { proc.player.stop(); });
            proc.deviceReportedLatency.store (0); proc.deviceBuffer.store (0); proc.deviceOutLatency.store (0); proc.visualOffsetMs.store (0);
            check (lines && shown && closed && proc.history.changeId() == before,
                   "D16 DIAGNOSTIC: the timing page shows the scheduling and audible positions, the device's reported latency (256) and buffer (512) apart and "
                   "their sum used (768), the calibration, the delay compensation, load and missed deadlines, the transition capacity's figures (CP12 review A); "
                   "read only; Esc closes (" + got.joinIntoString (" / ").substring (0, 400) + ")");
        }
        // items 44 / 53 / 56 (POLAR): FOLLOW in the transport row beside LOOP, HOME beside MIXER, the playback clock left of CPU
        for (auto size : { juce::Point<int> { 1024, 700 }, juce::Point<int> { 1440, 940 }, juce::Point<int> { 2056, 1224 } })
        {
            Rig r (22, size.x, size.y);
            auto& ed = *r.ed; auto& st = r.proc->editorState;
            const juce::String sz = " (" + juce::String (size.x) + " x " + juce::String (size.y) + ")";
            ed.setView (V::Pattern); ed.resized(); pump (3);
            auto midY = [] (juce::Component& c) { return c.getBounds().getCentreY(); };
            const int rightLimit = ed.bankBar.isVisible() ? ed.bankBar.getX() : ed.trkBox.getX();
            const bool followRow = ed.followBtn.isVisible() && std::abs (midY (ed.followBtn) - midY (ed.loopBtn)) <= 2 && ed.followBtn.getX() >= ed.loopBtn.getRight()
                                   && ed.followBtn.getRight() <= ed.tempoBox.getX();
            const bool homeRow = ed.homeBtn.isVisible() && std::abs (midY (ed.homeBtn) - midY (ed.mixerBtn)) <= 2 && ed.homeBtn.getX() >= ed.mixerBtn.getRight()
                                 && ed.homeBtn.getRight() <= rightLimit && ed.homeBtn.getButtonText() == "HOME";
            const bool notInBottom = ed.followBtn.getY() < ed.viewBtn.getY() - ed.viewBtn.getHeight();
            // FOLLOW works as before: its key and Cmd+F
            const bool f0 = st.follow;
            ed.followBtn.triggerClick(); settle();
            const bool f1 = st.follow;
            ed.keyPressed (juce::KeyPress ('f', juce::ModifierKeys::commandModifier, 0));
            const bool f2 = st.follow;
            check (followRow && homeRow && notInBottom && f1 != f0 && f2 == f0,
                   "items 44 / 53: FOLLOW in the transport row beside LOOP (out of the bottom row), HOME beside MIXER; FOLLOW's key and Cmd+F still toggle it" + sz);
            // HOME from the mixer while playing: the tracker's main screen, still playing
            ed.setView (V::Mixer); pump (3);
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            ed.homeBtn.triggerClick(); settle();
            check (st.view == V::Pattern && r.proc->player.isPlaying(), "item 53: HOME from the mixer - the pattern view, the song still playing" + sz);
            r.proc->withLock ([&] { r.proc->player.stop(); });
            // the clock: "mm:ss / mm:ss", the total one pass of the song, the current time moving with what is heard
            const auto tl = prv::songTimeline (r.proc->song);
            ed.clockComputedMs = 0.0;
            const auto stopped = ed.clockText();
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            for (int k = 0; k < 600; ++k) { buf.clear(); r.proc->processBlock (buf, midi); }   // (6 s)
            const auto playing = ed.clockText();
            r.proc->withLock ([&] { r.proc->player.stop(); r.proc->player.playBlock (0, 0); });
            const auto block = ed.clockText();
            r.proc->withLock ([&] { r.proc->player.stop(); });
            const int tot = (int) std::floor (tl.total + 1e-6);
            const juce::String totS = juce::String (tot / 60).paddedLeft ('0', 2) + ":" + juce::String (tot % 60).paddedLeft ('0', 2);
            const bool clockOk = ! ed.mr.clock.isEmpty() && ed.mr.clock.getRight() <= ed.mr.cpu.getX() && stopped.endsWith (" / " + totS)
                                 && playing.startsWith ("00:0") && playing != stopped && playing.endsWith (totS) && block.startsWith ("BLOCK ");
            check (clockOk, "item 56: the clock left of CPU - '" + stopped + "' stopped, '" + playing + "' after 6 s playing (the total "
                            + juce::String (tl.total, 2) + " s), '" + block + "' in BLOCK play" + sz);
        }
        // the other skins: no HOME key, FOLLOW where it was (MUTATOR's bottom row as a tab)
        {
            Rig r (21);
            auto& ed = *r.ed;
            ed.resized(); pump (3);
            check (! ed.homeBtn.isVisible() && ed.followBtn.getProperties()["prvTab"] == juce::var (true) && ed.mr.clock.isEmpty(),
                   "items 44 / 53 / 56 are POLAR's: MUTATOR keeps FOLLOW as it was, no HOME key, no clock");
        }
        // item 38 (PB-010 reopened): a click in the INSTRUMENTS list gives it the keyboard; its arrows pick instruments and never move
        // the pattern; Left / Right / Tab do nothing there; Return gives the page the keyboard back; Space still plays (the window's)
        for (int skin : { 22, 21 })
        {
            Rig r (skin);
            auto& ed = *r.ed; auto& st = r.proc->editorState;
            using F = PaulaProcessor::FocusSection;
            const juce::String sk = skin == 22 ? "POLAR: " : "MUTATOR: ";
            st.view = V::Pattern; ed.setView (V::Pattern); ed.refreshAll(); pump (3);
            st.line = 10; st.track = 1; st.column = 0; st.instrument = 0; ed.refreshAll();
            auto& list = ed.instruments.list;
            const auto e = mouseAt (list, { 8.0f, 8.0f });
            ed.focusClicks.mouseDown (e);
            if (list.onClick) list.onClick (2, e);
            pump (2);
            check (st.focus == F::Instruments && st.instrument == 2, sk + "item 38: a click on instrument 03 in the list gives the INSTRUMENTS list the keyboard (focus "
                   + juce::String ((int) st.focus) + ", instrument " + juce::String (st.instrument + 1) + ")");
            auto key = [&] (int code) { ed.keyPressed (juce::KeyPress (code)); pump (1); };
            key (juce::KeyPress::downKey); key (juce::KeyPress::downKey); key (juce::KeyPress::upKey);
            check (st.instrument == 3 && st.line == 10 && st.track == 1, sk + "item 38: Down, Down, Up pick instrument 04; the pattern's cursor stays on line 10, track 2 (line "
                   + juce::String (st.line) + ", track " + juce::String (st.track + 1) + ")");
            key (juce::KeyPress::leftKey); key (juce::KeyPress::rightKey); key (juce::KeyPress::tabKey);
            check (st.line == 10 && st.track == 1 && st.column == 0 && st.instrument == 3, sk + "item 38: Left, Right, Tab in the list move nothing in the pattern (track "
                   + juce::String (st.track + 1) + ", column " + juce::String (st.column) + ")");
            key (juce::KeyPress::endKey);
            const int last = st.instrument;
            key (juce::KeyPress::homeKey);
            check (last == prv::kMaxInstruments - 1 && st.instrument == 0 && st.line == 10, sk + "item 38: End / Home: the last instrument / the first; the pattern unmoved");
            check (! ed.instruments.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey)), sk + "item 38: Space is not the list's (play / stop stay the window's)");
            key (juce::KeyPress::returnKey);
            check (st.focus == F::Page, sk + "item 38: Return gives the page the keyboard back (focus " + juce::String ((int) st.focus) + ")");
            key (juce::KeyPress::downKey);
            check (st.line == 11 && st.instrument == 0, sk + "item 38: back on the page, Down moves the pattern's cursor again (line " + juce::String (st.line) + ")");
        }
        // item 18 (PG-032): a menu is never painted over by the focus line of the section that has the keyboard (at the sizes where
        // the centred menu reaches over the SEQUENCE list's edge, as in the owner's image p07_18)
        int crossings = 0;
        for (auto& d : kMacSizes)
        {
            Rig r (22, d[0], d[1]);
            auto& ed = *r.ed;
            using F = PaulaProcessor::FocusSection;
            ed.setView (V::Pattern); ed.refreshAll(); pump (3);
            ed.setFocusSection (F::Sequence); pump (2);
            std::vector<prv::ui::MenuItem> items;
            for (int i = 0; i < 14; ++i) items.push_back ({ "MENU ITEM " + juce::String (i + 1), [] {} });
            prv::ui::showMenu ("POSITION 029: BLOCK 038", std::move (items));
            pump (5);
            const auto panel = ed.choice.panelInParent(), seq = ed.sequence.getBounds();
            const int x = seq.getRight() - 1;   // (the focus line's right side)
            const bool crosses = panel.getX() < x && panel.getRight() > x && panel.getBottom() > seq.getY() && panel.getY() < seq.getBottom();
            const auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
            int y0 = std::max (panel.getY() + 4, seq.getY() + 4), y1 = std::min (panel.getBottom() - 4, seq.getBottom() - 4), red = 0, n = 0;
            const auto hot = prv::ui::Theme::skin.hot;
            for (int y = y0; y < y1; y += 3, ++n)
            {
                const auto c = img.getPixelAt (x, y);
                if (std::abs (c.getRed() - hot.getRed()) < 24 && std::abs (c.getGreen() - hot.getGreen()) < 24 && std::abs (c.getBlue() - hot.getBlue()) < 24) ++red;
            }
            if (! crosses) { ed.choice.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (2); continue; }   // (the menu clear of the list here)
            ++crossings;
            check (n > 5 && red == 0, juce::String (d[0]) + " x " + juce::String (d[1]) + ": item 18: the open menu over the SEQUENCE list's focus line - no focus line drawn across the menu ("
                   + juce::String (red) + " of " + juce::String (n) + " points the line's colour; menu " + panel.toString() + ", list " + seq.toString() + ")");
            snapTo (ed, out, "pw_item18_menu_over_focus_line_" + juce::String (d[0]) + ".png");
            ed.choice.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); pump (2);
            // the line itself is still drawn where no menu is
            const auto img2 = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
            const auto c2 = img2.getPixelAt (x, seq.getCentreY());
            check (std::abs (c2.getRed() - hot.getRed()) < 24 && std::abs (c2.getGreen() - hot.getGreen()) < 24, "item 18: with the menu closed the focus line is there again");
        }
        check (crossings > 0, "item 18: at least one window size where the menu reaches over the focus line (" + juce::String (crossings) + ")");
        // item 4: the zero line - a silent stereo sample; POLAR draws a light line across each channel's lane (the wave is cyan / blue)
        for (int skin : { 22 })
        {
            Rig r (skin);
            auto& ed = *r.ed;
            r.proc->withLock ([&]
            {
                auto& a = r.proc->song.instruments[0];
                a.data.assign (20000, 0); a.dataR.assign (20000, 0); a.loopStart = 0; a.loopLength = 0;
            });
            r.proc->editorState.instrument = 0; ed.refreshAll();
            ed.setView (V::SampleEdit); pump (5);
            auto& se = ed.sampleEditor;
            const auto img = se.createComponentSnapshot (se.getLocalBounds(), true, 1.0f);
            const int x0 = img.getWidth() / 4, x1 = img.getWidth() * 3 / 4;
            int lightRows = 0, bands = 0; bool inBand = false;
            for (int y = 0; y < img.getHeight(); ++y)
            {
                int light = 0;
                for (int x = x0; x < x1; ++x) { const auto c = img.getPixelAt (x, y); if (c.getRed() > 150 && c.getGreen() > 150 && c.getBlue() > 150) ++light; }
                const bool row = light > (x1 - x0) * 8 / 10;
                if (row) ++lightRows;
                if (row && ! inBand) ++bands;
                inBand = row;
            }
            check (bands >= 2, "POLAR: item 4: a silent stereo sample shows a light zero line in each lane (" + juce::String (bands) + " lines, "
                   + juce::String (lightRows) + " rows, snapshot " + juce::String (img.getWidth()) + " x " + juce::String (img.getHeight()) + ")");
            snapTo (ed, out, "pw_item04_zero_lines.png");
            ed.setView (V::Pattern); pump (2);
        }
        // (Production Workflow item 9, CP12 review priority 1) TRACK ORDER: track 2 dragged by its name to place 5 - everything with it,
        // its effect the same instance; one undo step, undone and redone; Esc cancels; refused while playing; the track menu's MOVE items
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& st = r.proc->editorState; auto& pat = ed.getPattern();
            auto& sg = r.proc->song;
            r.proc->withLock ([&]
            {
                sg.numTracks = 8;
                sg.trackNames[1] = "BASS"; sg.trackNames[4] = "PADS";
                prv::initFxSlot (sg.mixer.slot (prv::trackSlot (1, 0)), prv::FxType::Filter);
                sg.mixer.ch[1].volumeDb = -6.0f;
                for (int l = 0; l < 16; ++l) sg.blocks[0].at (l * 4, 1) = prv::Cell { (uint8_t) (13 + l), 2, 0, 0 };
            });
            r.proc->updateMixerEffects();
            st.fourTrackView = false; st.track = 0; ed.setView (V::Pattern); ed.refreshAll(); pump (5);
            snapTo (ed, out, "pw_item09_before.png");
            auto* fxBefore = r.proc->player.mixer().effectAt (prv::trackSlot (1, 0));
            const auto cellBefore = sg.blocks[0].at (4, 1);
            auto ev = [&] (juce::Point<float> at, juce::Point<float> down, juce::ModifierKeys mods, bool dragged)
            { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, mods, 0, 0, 0, 0, 0, &pat, &pat, juce::Time::getCurrentTime(), down, juce::Time::getCurrentTime(), 1, dragged); };
            const auto left = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier);
            auto nameOf = [&] (int slot) { const auto h = pat.headerRect (slot); return juce::Point<float> (h.getX() + 3.0f, h.getY() + h.getHeight() * 0.22f); };
            const auto from = nameOf (1), to = nameOf (4);
            const auto beforeUndo = r.proc->history.undoCount();
            pat.mouseDown (ev (from, from, left, false));
            pat.mouseDrag (ev ({ (from.x + to.x) * 0.5f, from.y }, from, left, true));
            pat.mouseDrag (ev (to, from, left, true)); pump (2);
            const int target = pat.trackDragTarget();
            snapTo (ed, out, "pw_item09_dragging.png");
            pat.mouseUp (ev (to, from, juce::ModifierKeys(), true)); pump (3);
            const bool moved = sg.trackNames[4] == "BASS" && sg.trackNames[3] == "PADS" && sg.trackNames[1].empty()
                               && sg.mixer.slot (prv::trackSlot (4, 0)).type == prv::FxType::Filter && sg.mixer.ch[4].volumeDb == -6.0f
                               && sg.blocks[0].at (4, 4) == cellBefore && r.proc->player.mixer().effectAt (prv::trackSlot (4, 0)) == fxBefore
                               && st.track == 4 && r.proc->history.undoCount() == beforeUndo + 1 && r.proc->history.nextUndoLabel() == "MOVE TRACK 2 TO 5";
            snapTo (ed, out, "pw_item09_after.png");
            ed.setView (V::Mixer); pump (3);
            snapTo (ed, out, "pw_item09_after_mixer.png");
            ed.setView (V::Pattern); pump (2);
            r.proc->history.undo(); pump (2);
            const bool undone = sg.trackNames[1] == "BASS" && sg.trackNames[4] == "PADS" && sg.mixer.slot (prv::trackSlot (1, 0)).type == prv::FxType::Filter
                                && sg.blocks[0].at (4, 1) == cellBefore && r.proc->player.mixer().effectAt (prv::trackSlot (1, 0)) == fxBefore && ! sg.usesTrackChannels();
            r.proc->history.redo(); pump (2);
            const bool redone = sg.trackNames[4] == "BASS" && r.proc->player.mixer().effectAt (prv::trackSlot (4, 0)) == fxBefore;
            r.proc->history.undo(); pump (2);
            // Esc cancels a drag
            pat.mouseDown (ev (from, from, left, false));
            pat.mouseDrag (ev (to, from, left, true));
            pat.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
            pat.mouseUp (ev (to, from, juce::ModifierKeys(), true)); pump (2);
            const bool cancelled = sg.trackNames[1] == "BASS" && pat.trackDragTarget() < 0 && r.proc->history.undoCount() == beforeUndo;
            // refused while playing
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            pat.mouseDown (ev (from, from, left, false));
            pat.mouseDrag (ev (to, from, left, true));
            pat.mouseUp (ev (to, from, juce::ModifierKeys(), true)); pump (2);
            const bool refusedPlaying = sg.trackNames[1] == "BASS" && r.proc->history.undoCount() == beforeUndo;
            r.proc->withLock ([&] { r.proc->player.stop(); });
            // the track menu (right-click on a note): MOVE THIS TRACK LEFT / RIGHT
            juce::StringArray asked; std::function<void (int)> answer;
            auto saved = prv::ui::menuHook();
            prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked = names; answer = f; };
            st.editMode = false;
            const auto cellAt = juce::Point<float> (pat.headerRect (1).getX() + 6.0f, pat.headerRect (1).getBottom() + 30.0f);
            pat.mouseDown (ev (cellAt, cellAt, juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier | juce::ModifierKeys::popupMenuClickModifier), false)); pump (2);
            prv::ui::menuHook() = saved;
            const int right = asked.indexOf ("MOVE THIS TRACK RIGHT (EVERYTHING WITH IT)");
            const bool menu = asked.contains ("MOVE THIS TRACK LEFT (EVERYTHING WITH IT)") && right >= 0;
            if (right >= 0 && answer) { answer (right); pump (2); }
            const bool byMenu = sg.trackNames[2] == "BASS" && r.proc->history.nextUndoLabel() == "MOVE TRACK 2 TO 3";
            check (target == 4 && moved && undone && redone && cancelled && refusedPlaying && menu && byMenu,
                   "POLAR: item 9: track 2 dragged by its name to place 5 - its notes, name, fader, effect (the same instance) and the cursor with it, "
                   "one undo step 'MOVE TRACK 2 TO 5', undone and redone; Esc cancels; refused while playing; the track menu's MOVE THIS TRACK LEFT / RIGHT ("
                   + juce::String ((int) target) + (moved ? " moved" : " NOT MOVED") + (undone ? " undone" : " NOT UNDONE") + (redone ? " redone" : " NOT REDONE")
                   + (cancelled ? " cancelled" : " NOT CANCELLED") + (refusedPlaying ? " refused-playing" : " MOVED WHILE PLAYING") + (menu ? " menu" : " NO MENU")
                   + (byMenu ? " by-menu" : " MENU DIDN'T MOVE") + ")");
        }
        // (item 13, owner testing corrections 22 Dec 2026, priority 1) G1-G8 under PAN on every track strip: in 1-8, 9-16 and ALL 16, at
        // three window sizes; one destination (another replaces it; the lit one again: the master); the tooltip names the group; one undo
        // step each; saved and read back; the sound not doubled (unity group = the master path, control -6 dB heard)
        int faderAt1440 = 0, faderAt2560 = 0;
        for (auto [w, h] : { std::pair<int, int> { 1440, 940 }, std::pair<int, int> { 1280, 800 }, std::pair<int, int> { 2056, 1224 }, std::pair<int, int> { 2560, 1440 } })
        {
            Rig r (22, w, h);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            r.proc->withLock ([&] { r.proc->song.numTracks = 16; r.proc->song.mixer.group[2].name = "PADS"; });
            ed.setView (V::Mixer); ed.refreshAll(); pump (5);
            const juce::String sz = " (" + juce::String (w) + " x " + juce::String (h) + ")";
            bool placed = true; juce::String where;
            for (int v = 0; v < 3; ++v)
            {
                mx.setStripView (v); mx.resized(); pump (3);
                for (int t = 0; t < 16; ++t)
                {
                    auto* strip = mx.stripAt (t);
                    const bool shown = strip != nullptr && strip->isVisible();
                    if (! shown) { if ((v == 0 && t < 8) || (v == 1 && t >= 8) || v == 2) { placed = false; where << " strip " << (t + 1) << " hidden in view " << v; } continue; }
                    const auto pb = mx.stripPanBounds (t), fb = mx.stripFaderBounds (t);
                    juce::Rectangle<int> prev;
                    for (int g = 0; g < prv::kGroups; ++g)
                    {
                        auto* k = mx.stripGroupKey (t, g);
                        const auto b = k != nullptr ? k->getBounds() : juce::Rectangle<int>();
                        const bool ok = k != nullptr && k->isVisible() && b.getWidth() >= 10 && b.getHeight() >= 10 && strip->getLocalBounds().contains (b)
                                        && b.getY() >= pb.getBottom() && b.getBottom() <= fb.getY() && (g == 0 || g == 4 || prev.getRight() <= b.getX())
                                        && (g < 4 || b.getY() >= mx.stripGroupKey (t, g - 4)->getBounds().getBottom());
                        if (! ok && placed) { placed = false; where << " view " << v << " track " << (t + 1) << " G" << (g + 1) << " at " << b.toString(); }
                        prev = b;
                    }
                }
            }
            check (placed, "item 13: G1-G8 in two rows under PAN on every track strip, above the fader, side by side, in 1-8, 9-16 and ALL 16" + sz + where);
            // (CP15 review s2) the inserts: all 8 on every shown strip (tracks, returns, master) in every view, no "+n", and a practical
            // fader (at least 45 units); a larger window gives its extra room to the fader, not to fewer inserts
            {
                bool ins = true; juce::String insWhy; int faderMin = 1 << 20, rowPx = 0;
                for (int v = 0; v < 3; ++v)
                {
                    mx.setStripView (v); mx.resized(); pump (2);
                    for (int st = 0; st < prv::ui::MixerPage::kFirstGroupStrip; ++st)
                    {
                        auto* strip = mx.stripAt (st);
                        if (strip == nullptr || ! strip->isVisible()) continue;
                        int vis = 0;
                        for (auto* b : mx.stripInsertKeys (st)) vis += b->isVisible() && strip->getLocalBounds().contains (b->getBounds());
                        const auto fb = mx.stripFaderBounds (st);
                        faderMin = std::min (faderMin, fb.getHeight()); rowPx = mx.stripRowHeight (st);
                        if ((vis != 8 || mx.stripMoreKey (st)->isVisible() || fb.getHeight() < (int) (prv::ui::Theme::px * 45.0f) - 1) && ins)
                        { ins = false; insWhy << " view " << v << " strip " << (st + 1) << ": " << vis << " inserts, fader " << fb.getHeight() << " px"; }
                    }
                }
                if (w == 1440) faderAt1440 = faderMin;
                if (w == 2560) faderAt2560 = faderMin;
                check (ins, "CP15 review s2: all 8 inserts on every strip in 1-8, 9-16 and ALL 16, no +n, fader at least 45 units" + sz
                            + " - rows " + juce::String (rowPx) + " px, shortest fader " + juce::String (faderMin) + " px" + insWhy);
                if (w == 2560)
                    check (faderAt2560 > faderAt1440 && faderAt1440 > 0, "CP15 review s2: the larger window's extra room goes to the faders (2560 x 1440: "
                                                                         + juce::String (faderAt2560) + " px; 1440 x 940: " + juce::String (faderAt1440) + " px)");
                mx.setStripView (0); mx.resized(); pump (2);
            }
            // (CP16 review s3 - s5) FULL / FADERS through the toolbar keys in 1-8, 9-16, ALL 16 and GROUPS: FULL all 8 inserts, FADERS none;
            // both keep the name, EQ, sends (tracks, groups), PAN, G1-G8 (all but the master), the fader, its meter and M / S; the faders level
            // across every shown strip; FADERS gives the insert rack's room to the faders; the insert rows stay compact whatever the window;
            // switching changes nothing in the song (its bytes, the undo list, the change count) and doesn't stop playback
            {
                const float px = prv::ui::Theme::px;
                auto& song = r.proc->song;
                const auto bytes0 = prv::writeSong (song);
                const int undo0 = r.proc->history.undoCount(); const auto change0 = r.proc->history.changeId();
                r.proc->player.playSong (0);
                bool keysOk = true, rowsOk = true; juce::String why, nums;
                float travel[2][4] = {}; int insRow = 0;
                const char* vName[4] = { "1-8", "9-16", "ALL 16", "GROUPS" };
                for (int mode = 0; mode < 2; ++mode)
                {
                    (mode ? mx.fadersKey() : mx.fullKey()).triggerClick(); settle();
                    if (mx.fadersMode() != (mode == 1)) { keysOk = false; why << " the " << (mode ? "FADERS" : "FULL") << " key didn't select it"; }
                    if (mx.fullKey().getToggleState() == (mode == 1) || mx.fadersKey().getToggleState() != (mode == 1) || ! mx.fullKey().isVisible() || ! mx.fadersKey().isVisible())
                    { keysOk = false; why << " keys' lit state wrong in " << (mode ? "FADERS" : "FULL"); }
                    for (int v = 0; v < 4; ++v)
                    {
                        if (v < 3) { mx.showGroupsView (false); mx.setStripView (v); } else mx.showGroupsView (true);
                        mx.resized(); pump (2);
                        int fy = -1, fh = -1, shown = 0; float tMin = 1.0e9f;
                        for (int st = 0; st < prv::ui::MixerPage::kFirstGroupStrip + prv::kGroups; ++st)
                        {
                            auto* strip = mx.stripAt (st);
                            if (strip == nullptr || ! strip->isVisible()) continue;
                            ++shown;
                            const bool isTrack = st < 16, isGroup = st >= prv::ui::MixerPage::kFirstGroupStrip, isMaster = st == 18;
                            int vis = 0;
                            for (auto* b : mx.stripInsertKeys (st)) vis += b->isVisible() && strip->getLocalBounds().contains (b->getBounds());
                            const bool insOk = (mode == 0 ? vis == 8 : vis == 0) && ! mx.stripMoreKey (st)->isVisible();
                            bool sendsOk = true, gOk = true;
                            if (isTrack || isGroup) for (int sd = 0; sd < 2; ++sd) sendsOk = sendsOk && mx.stripSendBar (st, sd)->isVisible() && mx.stripSendBar (st, sd)->getHeight() >= 8;
                            if (! isMaster) for (int g = 0; g < prv::kGroups; ++g) gOk = gOk && mx.stripGroupKey (st, g)->isVisible() && mx.stripGroupKey (st, g)->getHeight() >= 8;
                            const bool panOk = isMaster || mx.stripPanBounds (st).getHeight() >= 8;
                            const bool msOk = isMaster || (mx.stripMuteKey (st)->isVisible() && mx.stripMuteKey (st)->getHeight() >= 8);
                            const auto fb = mx.stripFaderBounds (st);
                            if (fy < 0) { fy = fb.getY(); fh = fb.getHeight(); }
                            const bool level = fb.getY() == fy && fb.getHeight() == fh;
                            if ((! insOk || ! sendsOk || ! gOk || ! panOk || ! msOk || ! level || mx.stripMeterHeight (st) < mx.stripFaderTravel (st) - 1.0f) && keysOk)
                            {
                                keysOk = false;
                                why << " " << (mode ? "FADERS" : "FULL") << " " << vName[v] << " strip " << (st + 1) << ": inserts " << vis << (insOk ? "" : " WRONG")
                                    << (sendsOk ? "" : " SENDS MISSING") << (gOk ? "" : " G KEYS MISSING") << (panOk ? "" : " PAN MISSING") << (msOk ? "" : " M/S MISSING")
                                    << (level ? "" : " FADER NOT LEVEL") << " fader " << fb.toString();
                            }
                            tMin = std::min (tMin, mx.stripFaderTravel (st));
                            if (mode == 0) insRow = std::max (insRow, mx.stripRowHeight (st));
                        }
                        if (shown < (v == 2 ? 19 : 11)) { keysOk = false; why << " " << vName[v] << " showed only " << shown << " strips"; }
                        travel[mode][v] = tMin;
                    }
                }
                rowsOk = insRow <= (int) std::lround (px * 6.5f) + 1 && insRow >= 10;
                bool longer = true;
                for (int v = 0; v < 4; ++v)
                {
                    nums << " " << vName[v] << " " << juce::roundToInt (travel[0][v]) << " / " << juce::roundToInt (travel[1][v]);
                    longer = longer && travel[1][v] >= travel[0][v] + 8.0f * (float) insRow * 0.9f && travel[0][v] >= px * 39.0f;
                }
                check (keysOk, "CP16 review s4: FULL (8 inserts) and FADERS (none) by the toolbar keys in 1-8, 9-16, ALL 16 and GROUPS - names, EQ, sends, PAN, "
                               "G1-G8, faders, meters and M / S kept, faders level" + sz + why);
                check (longer, "CP16 review s4 / s5: FADERS gives the insert rack's room to the faders - travel FULL / FADERS px:" + nums + sz);
                check (rowsOk, "CP16 review s3: the insert rows stay compact whatever the window - " + juce::String (insRow) + " px = "
                               + juce::String (insRow / px, 1) + " units (at most 6.5)" + sz);
                mx.showGroupsView (false); mx.setStripView (0); mx.fullKey().triggerClick(); settle();
                const auto bytes1 = prv::writeSong (song);
                const bool same = bytes0 == bytes1 && r.proc->history.undoCount() == undo0 && r.proc->history.changeId() == change0 && r.proc->player.isPlaying();
                r.proc->player.stop();
                check (same, "CP16 review s4: switching FULL / FADERS changes nothing in the song - no undo step, no change, the same bytes - and playback carries on" + sz
                             + (bytes0 == bytes1 ? "" : " BYTES DIFFER") + (r.proc->history.undoCount() == undo0 ? "" : " UNDO STEP ADDED")
                             + (r.proc->history.changeId() == change0 ? "" : " CHANGE COUNTED"));
                if (w == 1440 || w == 2560) std::printf ("  CP16 s5 travel %d x %d: FULL / FADERS%s, insert row %d px\n", w, h, nums.toRawUTF8(), insRow);
            }
            if (w != 1440) continue;
            mx.setStripView (0); mx.resized(); pump (2);
            // (CP16 review s4) the mode is an app preference: a new editor opens in the last one chosen; with none saved, FULL
            {
                const auto saved = prv::prefs().getValue ("mixerFadersView");
                mx.setFadersMode (true);
                bool remembered = false, back = false, firstFull = false;
                { Rig r2 (22, 1440, 940); remembered = r2.ed->mixer.fadersMode(); }
                mx.setFadersMode (false);
                { Rig r2 (22, 1440, 940); back = ! r2.ed->mixer.fadersMode(); }
                prv::prefs().removeValue ("mixerFadersView");
                { Rig r2 (22, 1440, 940); firstFull = ! r2.ed->mixer.fadersMode(); }
                if (saved.isNotEmpty()) prv::prefs().setValue ("mixerFadersView", saved);
                prv::prefs().saveIfNeeded();
                check (remembered && back && firstFull, juce::String ("CP16 review s4: FULL / FADERS is remembered as an app preference (a new editor opens in FADERS ")
                                                        + (remembered ? "yes" : "NO") + ", in FULL " + (back ? "yes" : "NO") + "; with none saved FULL " + (firstFull ? "yes" : "NO") + ")");
            }
            // (CP16 review s7) a group's VOLUME / SENDS / BALANCE: right-click AUTOMATE on its strip (the AUTOMATION panel opens on it), PRE / POST
            // still there; the list offers its controls; a send that would close a loop: not offered, the reason given; MODULATION's target menu
            {
                auto& sg = r.proc->song;
                const auto savedHook = prv::ui::menuHook();
                juce::StringArray asked; juce::String title; std::function<void (int)> answer;
                prv::ui::menuHook() = [&] (const juce::String& t, const juce::StringArray& names, std::function<void (int)> f) { title = t; asked = names; answer = f; };
                auto pick = [&] (const juce::String& startsWith) { for (int i = 0; i < asked.size(); ++i) if (asked[i].startsWith (startsWith)) { if (answer) answer (i); settle(); return true; } return false; };
                r.proc->withLock ([&] { sg.mixer.trackDest[0] = 1; });
                ed.setView (V::Mixer); mx.showGroupsView (true); mx.refresh(); pump (3);
                const int gs = prv::ui::MixerPage::kFirstGroupStrip;
                const int G = prv::kModGroupStripBase;
                bool faderOk = false, sendOk = false, balOk = false, prePost = false;
                asked.clear(); mx.stripFader (gs)->onColourMenu(); settle();
                faderOk = asked.contains ("VU METER COLOUR...") && pick ("AUTOMATE ITS VOLUME") && ed.automation.selectedName().contains ("VOLUME") && ed.automation.targets()[(size_t) ed.automation.selectedTarget()].target == G;
                ed.setView (V::Mixer); mx.showGroupsView (true); mx.refresh(); pump (3);
                asked.clear(); mx.stripSendBar (gs, 0)->onRightClick(); settle();
                const int undo0 = r.proc->history.undoCount();
                prePost = pick ("MAKE IT PRE-FADER") && sg.mixer.group[0].sendPre[0] && r.proc->history.undoCount() == undo0 + 1;
                asked.clear(); mx.stripSendBar (gs, 0)->onRightClick(); settle();
                sendOk = pick ("AUTOMATE (DRAW") && ed.automation.targets()[(size_t) ed.automation.selectedTarget()].target == G && ed.automation.targets()[(size_t) ed.automation.selectedTarget()].param == 1;
                ed.setView (V::Mixer); mx.showGroupsView (true); mx.refresh(); pump (3);
                asked.clear(); mx.stripPanBar (gs)->onRightClick(); settle();
                balOk = pick ("AUTOMATE ITS BALANCE") && ed.automation.targets()[(size_t) ed.automation.selectedTarget()].param == 3;
                bool listed = true;
                for (int pIdx = 0; pIdx < 4; ++pIdx) { bool f = false; for (const auto& tg : ed.automation.targets()) f = f || (tg.target == G && tg.param == pIdx); listed = listed && f; }
                check (faderOk && prePost && sendOk && balOk && listed, juce::String ("CP16 review s7: group 1's strip - right-click AUTOMATE on its fader / send A / BALANCE opens the AUTOMATION panel on it (")
                       + (faderOk ? "fader" : "FADER NO") + ", " + (sendOk ? "send" : "SEND NO") + ", " + (balOk ? "balance" : "BALANCE NO") + "); PRE / POST in the send's menu, one undo step "
                       + (prePost ? "yes" : "NO") + "; its four controls in the list " + (listed ? "yes" : "NO"));
                // a loop: return A into group 1 - its send A can't move (not offered; the menu says why); send B can
                r.proc->withLock ([&] { sg.mixer.group[0].sendPre[0] = false; sg.mixer.ret[0].dest = 1; });
                ed.automation.refresh(); mx.refresh(); pump (3);
                bool aOffered = false, bOffered = false;
                for (const auto& tg : ed.automation.targets()) { aOffered = aOffered || (tg.target == G && tg.param == 1); bOffered = bOffered || (tg.target == G && tg.param == 2); }
                ed.setView (V::Mixer); mx.showGroupsView (true); mx.refresh(); pump (3);
                asked.clear(); mx.stripSendBar (gs, 0)->onRightClick(); settle();
                const bool why = pick ("CAN'T BE AUTOMATED OR MODULATED") && ed.statusText.contains ("NOT AUTOMATED") && ed.statusText.contains ("LOOP");
                // MODULATION's target menu: A GROUP'S ... > GROUP 1 > SEND A refused (the loop), BALANCE added
                auto& mp = mx.modPageView();
                juce::String mpStatus; mp.onStatus = [&] (const juce::String& t) { mpStatus = t; };
                r.proc->withLock ([&] { prv::initModulator (sg.mixer.mods.mod[0], prv::ModSource::Lfo); });
                mp.select (0); mp.refresh();
                auto viaMenu = [&] (const char* param) { asked.clear(); mp.showTargetMenu(); settle(); return pick ("A GROUP'S VOLUME") && pick ("GROUP 1") && pick (param); };
                const bool refusedRoute = viaMenu ("SEND A") && mpStatus.startsWith ("NOT ADDED") && ! sg.mixer.mods.mod[0].route[0].valid();
                const bool added = viaMenu ("BALANCE") && sg.mixer.mods.mod[0].route[0].target == G && sg.mixer.mods.mod[0].route[0].param == 3;
                check (! aOffered && bOffered && why && refusedRoute && added, juce::String ("CP16 review s7: return A into group 1 - group 1's SEND A not offered for automation ")
                       + (! aOffered ? "yes" : "NO") + " (send B is " + (bOffered ? "yes" : "NO") + "), its right-click says why " + (why ? "yes" : "NO")
                       + "; MODULATION: a route on it refused with the reason " + (refusedRoute ? "yes" : "NO") + ", on its BALANCE added " + (added ? "yes" : "NO") + " (" + mpStatus + ")");
                prv::ui::menuHook() = savedHook;
                r.proc->withLock ([&] { sg.mixer.ret[0].dest = 0; sg.mixer.trackDest[0] = 0; sg.mixer.mods.mod[0] = prv::Modulator {}; for (auto& b : sg.blocks) b.lanes.clear(); });
                // (CP17 review s3) no loop by any route: a modulator that is OFF but holds a route on group 1's send A still counts (SEND A can't
                // go into group 1 - switching it on later can't close a circle); a modulator edit that would loop is refused; a lane added,
                // the routing refused, the lane undone, the routing made (the redo of the lane gone), undone and redone - valid at every step
                {
                    mx.showGroupsView (false); mx.refresh(); pump (2);
                    auto validNow = [&] { return prv::mixroute::valid (sg.mixer, nullptr, sg.movedGroupSends()); };
                    auto retKey = [&] { mx.refresh(); pump (1); mx.stripGroupKey (16, 0)->triggerClick(); settle(); };   // (SEND A's G1, as it stands now)
                    r.proc->withLock ([&] { sg.mixer.mods.mod[1] = prv::Modulator {}; sg.mixer.mods.mod[1].route[0] = { G, 1, 0.5f, 0.5f, "GROUP 1: SEND A" }; });
                    mx.refresh(); pump (2);
                    retKey();
                    const bool offCounted = ! sg.mixer.mods.mod[1].on() && sg.mixer.ret[0].dest == 0 && validNow();
                    r.proc->withLock ([&] { sg.mixer.mods.mod[1] = prv::Modulator {}; });
                    retKey();   // (no route now: allowed)
                    const bool allowedThen = sg.mixer.ret[0].dest == 1;
                    mp.select (2); mp.refresh();
                    r.proc->withLock ([&] { prv::initModulator (sg.mixer.mods.mod[2], prv::ModSource::Lfo); });
                    mpStatus.clear();
                    mp.addRoute ({ G, 1, 0.5f, 0.5f, "GROUP 1: SEND A" });
                    const bool modEditRefused = ! sg.mixer.mods.mod[2].route[0].valid() && mpStatus.startsWith ("NOT ADDED") && validNow();
                    retKey(); // (back to the master)
                    r.proc->withLock ([&] { sg.mixer.mods.mod[2] = prv::Modulator {}; });
                    // undo / redo
                    r.proc->history.block (0, "UI2 LANE");
                    r.proc->withLock ([&] { prv::AutoLane l; l.target = G; l.param = 1; l.points = { { 0.0f, 0.4f, 0.0f } }; sg.blocks[0].lanes.push_back (l); });
                    bool steps = validNow();
                    retKey(); steps = steps && sg.mixer.ret[0].dest == 0 && validNow();          // (refused: the lane moves the send)
                    r.proc->history.undo(); ed.refreshAll(); mx.refresh(); pump (2); steps = steps && sg.blocks[0].lanes.empty() && validNow();
                    retKey(); steps = steps && sg.mixer.ret[0].dest == 1 && validNow() && ! r.proc->history.canRedo();   // (the lane's redo gone)
                    r.proc->history.undo(); ed.refreshAll(); pump (2); steps = steps && sg.mixer.ret[0].dest == 0 && validNow();
                    r.proc->history.redo(); ed.refreshAll(); pump (2); steps = steps && sg.mixer.ret[0].dest == 1 && sg.blocks[0].lanes.empty() && validNow();
                    check (offCounted && allowedThen && modEditRefused && steps, juce::String ("CP17 review s3: no loop by any route - an OFF modulator's route on a group send counts ")
                           + (offCounted ? "yes" : "NO") + " (without it the return goes in " + (allowedThen ? "yes" : "NO") + "); a modulator edit that would loop refused " + (modEditRefused ? "yes" : "NO")
                           + "; lane / routing / undo / redo valid at every step, the lane's redo dropped by the routing edit " + (steps ? "yes" : "NO"));
                    r.proc->withLock ([&] { sg.mixer.ret[0].dest = 0; for (auto& b : sg.blocks) b.lanes.clear(); });
                }
                mx.showGroupsView (false); mx.refresh(); pump (2);
            }
            // (CP18 review s2 / s3) SUBGROUP DUCKING in the app: the kick on track 1 triggers, the bass (tracks 5 and 6) in group 3 - G3 in the
            // DUCKED row is one key and one undo step; every way rule 1 could break is refused before anything changes, with no undo step and
            // the parts named in the DUCK panel - the kick into the ducked group, a new trigger inside it, the kick's send raised into a return
            // that goes there, a strip paste / preset (a mixer edit) doing the same, a lane put on that send, a modulator's route on it;
            // a return into the ducked group is fine while no trigger reaches it; LINE UP one undo step; something that slipped past the
            // checks (planted straight into the song) is suspended by the safety net - kept, shown as !G3, named - and G3 then turns it off
            {
                Rig rd (22, 1440, 940);
                auto& edd = *rd.ed; auto& mxd = edd.getMixer(); auto& sd = rd.proc->song;
                auto& hist = rd.proc->history;
                rd.proc->withLock ([&] { sd.numTracks = 8; sd.mixer = prv::MixerSettings {}; sd.mixer.duck.aligned = true; sd.mixer.group[2].name = "BASS"; for (auto& b : sd.blocks) b.lanes.clear(); });
                rd.proc->updateMixerEffects();
                edd.setView (PaulaProcessor::EditorState::View::Mixer); edd.refreshAll(); mxd.setDuckPanel (true); pump (3);
                mxd.toggleTrackGroup (4, 2); mxd.toggleTrackGroup (5, 2); mxd.toggleDuckTrack (true, 0); pump (2);
                const int u0 = hist.undoCount();
                mxd.toggleDuckGroup (2); pump (2);
                const bool oneKey = sd.mixer.duck.toGroups == (1u << 2) && hist.undoCount() == u0 + 1 && edd.statusText.contains ("GROUP 3 (BASS) DIPS");
                auto refusedHere = [&] (std::function<void()> act, std::function<bool()> unchanged, const char* mustSay)
                {
                    const int u = hist.undoCount();
                    const auto before = sd.mixer.duck;
                    act(); pump (2);
                    return unchanged() && hist.undoCount() == u && sd.mixer.duck == before && mxd.duckWhyText().contains (mustSay) && mxd.duckWhyText().contains ("GROUP 3 (BASS)");
                };
                const bool kickIn = refusedHere ([&] { mxd.setTrackDestination (0, 3); }, [&] { return sd.mixer.trackDest[0] == 0; }, "TRACK 1");
                const bool newTrigger = refusedHere ([&] { mxd.toggleDuckTrack (true, 4); }, [&] { return sd.mixer.duck.from == 1u; }, "TRACK 5");
                // return A into the ducked group: fine while the kick's send A is at zero (and nothing can move it)
                const int u1 = hist.undoCount();
                mxd.toggleReturnDest (0, 2); pump (2);
                const bool retFine = sd.mixer.ret[0].dest == 3 && hist.undoCount() == u1 + 1;
                const bool sendRaise = refusedHere ([&] { mxd.sendRaiseRefused (false, 0, 0); }, [&] { return sd.mixer.ch[0].send[0] == 0.0f; }, "RETURN A");
                const bool pasted = refusedHere ([&] { mxd.editMixer ("PASTE TRACK 1", false, [] (prv::MixerSettings& m) { m.ch[0].send[0] = 0.4f; }); }, [&] { return sd.mixer.ch[0].send[0] == 0.0f; }, "RETURN A");
                const bool laneOn = refusedHere ([&] { edd.automateControl (prv::kModStripBase + 0, 1); }, [&] { for (const auto& b : sd.blocks) if (! b.lanes.empty()) return false; return true; }, "RETURN A")
                                    && edd.statusText.contains ("NOT AUTOMATED");
                const bool modRoute = refusedHere ([&] { mxd.editMixer ("MOD 1 > TRACK 1: SEND A", false, [] (prv::MixerSettings& m) { prv::initModulator (m.mods.mod[0], prv::ModSource::Lfo); m.mods.mod[0].route[0] = { prv::kModStripBase + 0, 1, 0.5f, 0.5f, "TRACK 1: SEND A" }; }); },
                                                   [&] { return ! sd.mixer.mods.mod[0].route[0].valid(); }, "AUTOMATION");
                hist.undo(); edd.refreshAll(); pump (2);   // (return A back to the master)
                // LINE UP: one undo step each way
                const int u2 = hist.undoCount();
                mxd.setDuckLineUp (false); pump (1);
                const bool lineUp = ! sd.mixer.duck.aligned && hist.undoCount() == u2 + 1;
                hist.undo(); edd.refreshAll(); pump (2);
                const bool lineUpUndo = sd.mixer.duck.aligned;
                // the safety net: the kick put straight into group 3 (as nothing in the app can) - suspended, kept, shown, named; G3 then: off.
                // (CP20 review s2 / s3) the net runs in the editor's own timer: startTimerHz (60), once every 16 frames ((frame & 15) == 6 in
                // PaulaEditor::timerCallback, before ++frame) - about every 267 ms. It is waited for by a monotonic clock, up to 3 s (pump (1)
                // can return having run nothing on macOS - NEW-042: CP20's run 51175282633 failed when the old wait, 40 x pump (1), ended
                // first). Its state is captured before G3 is touched. Planted at each of the 16 phases of the frame counter; the old wait is
                // timed at each too (a measurement, not asserted); and a negative control - the editor's timer stopped, so the net can't run -
                // must end the same wait without a suspension
                using SteadyClock = std::chrono::steady_clock;
                auto msSince = [] (SteadyClock::time_point t) { return std::chrono::duration<double, std::milli> (SteadyClock::now() - t).count(); };
                struct NetSeen { bool ok = false; double ms = 0.0, oldMs = 0.0; bool oldReached = false; uint32_t susp = 0, cfg = 0, eff = 0; int dest = 0; juce::String why; };
                auto capture = [&] (NetSeen& r)   // (everything the check reads, before anything clears it)
                {
                    r.susp = sd.mixer.duck.suspended; r.cfg = sd.mixer.duck.toGroups; r.eff = sd.mixer.duck.groupsNow();
                    r.dest = sd.mixer.trackDest[0]; r.why = mxd.duckWhyText();
                    r.ok = r.susp == (1u << 2) && r.cfg == (1u << 2) && r.eff == 0 && r.why.contains ("GROUP 3 (BASS)'S DUCK IS SUSPENDED") && r.why.contains ("TRACK 1");
                };
                auto plantAndWait = [&] (double limitMs, bool timeOldWait)
                {
                    NetSeen r;
                    rd.proc->withLock ([&] { sd.mixer.trackDest[0] = 3; });
                    const auto t0 = SteadyClock::now();
                    if (timeOldWait)
                    {
                        for (int i = 0; i < 40 && sd.mixer.duck.suspended == 0; ++i) pump (1);   // (the old wait, timed only)
                        r.oldMs = msSince (t0); r.oldReached = sd.mixer.duck.suspended != 0;
                    }
                    while (sd.mixer.duck.suspended == 0 && msSince (t0) < limitMs) pump (5);
                    r.ms = msSince (t0);
                    mxd.refresh(); settle();
                    capture (r);
                    return r;
                };
                auto unplant = [&]   // (the fixture put back: the kick to the master, the net's mark and its note cleared - G3 stays ducked)
                {
                    rd.proc->withLock ([&] { sd.mixer.trackDest[0] = 0; sd.mixer.duck.suspended = 0; });
                    mxd.sayDuckNotes ({}); mxd.refresh(); settle();
                };
                auto stateText = [] (const NetSeen& r)
                {
                    return "suspended " + juce::String ((int) r.susp) + ", groups set " + juce::String ((int) r.cfg) + ", groups active " + juce::String ((int) r.eff)
                         + ", track 1 to " + juce::String (r.dest) + ", after " + juce::String ((int) r.ms) + " ms, panel \"" + r.why.substring (0, 120) + "\"";
                };
                const int uPhases = hist.undoCount();
                juce::String phaseFails; int phasesOk = 0, oldReached = 0; double slowest = 0.0, oldShortest = 1.0e9, oldLongest = 0.0;
                for (unsigned k = 0; k < 16; ++k)
                {
                    const auto tp = SteadyClock::now();   // (wait for the frame counter's phase k - the next timer tick tests it)
                    while ((edd.frame & 15u) != k && msSince (tp) < 2000.0) pump (1);
                    const auto r = plantAndWait (3000.0, true);
                    if (r.ok) ++phasesOk; else phaseFails << " [phase " << (int) k << ": " << stateText (r) << "]";
                    oldReached += r.oldReached ? 1 : 0;
                    slowest = std::max (slowest, r.ms); oldShortest = std::min (oldShortest, r.oldMs); oldLongest = std::max (oldLongest, r.oldMs);
                    unplant();
                }
                const bool phasesNoUndo = hist.undoCount() == uPhases;
                // negative control: the editor's timer stopped - the net can't run, so the same wait must end with nothing suspended
                edd.stopTimer();
                const auto neg = plantAndWait (3000.0, false);
                edd.startTimerHz (60);
                unplant();
                const bool negOk = ! neg.ok && neg.susp == 0 && neg.ms >= 3000.0;
                // the original step, with the clock-bounded wait: suspended, kept, named - read before G3 is touched; then G3 turns it off
                const auto seen = plantAndWait (3000.0, false);
                const bool suspended = seen.ok;
                const int u3 = hist.undoCount();
                mxd.toggleDuckGroup (2); settle();
                const bool offAfter = sd.mixer.duck.toGroups == 0 && sd.mixer.duck.suspended == 0 && hist.undoCount() == u3 + 1;
                const bool phases = phasesOk == 16 && phasesNoUndo;
                check (phases && negOk, juce::String ("CP20 review s2 / s3: the ducking safety net (the editor's 60 Hz timer, every 16th frame) planted at all 16 phases: suspended, kept, named ")
                       + juce::String (phasesOk) + " / 16, slowest " + juce::String ((int) slowest) + " ms (bound 3000), no undo step " + (phasesNoUndo ? "yes" : "NO")
                       + "; negative control (the timer stopped): nothing suspended after " + juce::String ((int) neg.ms) + " ms " + (negOk ? "yes" : "NO")
                       + " - measured, not asserted: the old wait (40 x pump (1)) took " + juce::String ((int) oldShortest) + " - " + juce::String ((int) oldLongest)
                       + " ms and saw the net in " + juce::String (oldReached) + " / 16 phases" + phaseFails + (negOk ? juce::String() : " [control: " + stateText (neg) + "]"));
                check (oneKey && kickIn && newTrigger && retFine && sendRaise && pasted && laneOn && modRoute && lineUp && lineUpUndo && suspended && offAfter,
                       juce::String ("CP18 review s2 / s3: G3 ducks the bass group in one key and one undo step ") + (oneKey ? "yes" : "NO")
                       + "; refused before changing anything, no undo step, the parts named: the kick into G3 " + (kickIn ? "yes" : "NO") + ", track 5 as a trigger " + (newTrigger ? "yes" : "NO")
                       + "; return A into G3 fine while the kick doesn't send there " + (retFine ? "yes" : "NO") + "; then refused: the kick's send A raised " + (sendRaise ? "yes" : "NO")
                       + ", a paste setting it " + (pasted ? "yes" : "NO") + ", a lane on it " + (laneOn ? "yes" : "NO") + ", a modulator's route on it " + (modRoute ? "yes" : "NO")
                       + "; LINE UP one undo step " + (lineUp && lineUpUndo ? "yes" : "NO") + "; slipped past (planted): suspended, kept, named " + (suspended ? "yes" : "NO")
                       + (suspended ? juce::String() : " (" + stateText (seen) + ")")
                       + ", then G3 turns it off in one step " + (offAfter ? "yes" : "NO"));
            }
            // (CP16 review s8) the BOUNCE dialog on the PW08 demonstration song (LOW with an EQ boost and a DRIVE on tracks 1 and 3, HIGH on 2):
            // A and B make a new instrument and change no note (D4); C safe replaces in place, its notes one C-3; C used elsewhere waits for
            // CLONE AND REMAP or REPLACE EVERYWHERE and then touches only this range; CANCEL makes nothing; the highlighted notes as before;
            // a group; each a single undo step
            {
                Rig rb (22, 1440, 940);
                auto& edb = *rb.ed; auto& bp = edb.bouncePanel; auto& sgb = rb.proc->song;
                auto load = [&] (int variant, bool toGroup)
                {
                    auto s = prv::poc::bounceDemoSong (variant);
                    if (toGroup) s->mixer.trackDest[0] = 1;
                    rb.proc->exchangeSong (*s); rb.proc->updateMixerEffects(); edb.refreshAll(); pump (3);
                    edb.askBounce(); bp.open (0, 0, 15, 0, 2, true, 0); pump (2);
                };
                auto waitDone = [&] { waitUntil ([&] { return ! bp.jobPending(); }); pump (3); };   // (CP20 review s3: by the clock)
                auto cellsOf = [&] { juce::String c; for (const auto& b : sgb.blocks) for (int l = 0; l < b.lines; ++l) for (int t = 0; t < sgb.numTracks; ++t) { const auto& x = b.at (l, t); c << (int) x.note << "." << (int) x.instr << " "; } return c; };
                auto bounceIn = [&] (const juce::String& prefix) { for (int i = 2; i < prv::kMaxInstruments; ++i) if (juce::String (sgb.instruments[(size_t) i].name).startsWith (prefix)) return i; return -1; };
                juce::String why; bool ok;
                // A
                load (0, false);
                const auto cells0 = cellsOf(); const int u0 = rb.proc->history.undoCount();
                bp.setWhat (1); bp.setInstrument (0); bp.setMode (0); bp.bounce(); waitDone();
                const int sA = bounceIn ("BOUNCE A");
                const bool aOk = sA >= 2 && sgb.instruments[(size_t) sA].asRecorded && cellsOf() == cells0 && ! sgb.instruments[0].asRecorded && rb.proc->history.undoCount() == u0 + 1 && ! bp.isVisible();
                rb.proc->history.undo(); edb.refreshAll();
                const bool aUndo = bounceIn ("BOUNCE A") < 0 && cellsOf() == cells0;
                // B
                load (0, false);
                bp.setWhat (1); bp.setInstrument (0); bp.setMode (1); bp.bounce(); waitDone();
                const int sB = bounceIn ("BOUNCE B");
                const bool bOk = sB >= 2 && sgb.instruments[(size_t) sB].eq.anyOn() && sgb.mixer.inst[sB][0].type == prv::FxType::Drive
                                 && sgb.mixer.inst[sB][0].fxId != sgb.mixer.inst[0][0].fxId && cellsOf() == cells0;
                // C, safe
                load (0, false);
                bp.setWhat (1); bp.setInstrument (0); bp.setMode (2);
                const auto place = prv::oneNotePlace (sgb, 0, prv::BounceRange { 0, 0, 15, 0, 2 });
                const bool cLabel = bp.applyLabel() == "BOUNCE AND REPLACE" && bp.canBounce() && ! bp.cloneBtn.isVisible();
                bp.bounce(); waitDone();
                const auto& oneCell = sgb.blocks[0].at (place.line, place.track);
                const bool cOk = cLabel && place.track >= 0 && sgb.instruments[0].asRecorded && sgb.instruments[0].eq.anyOn() && oneCell.note == 37 && oneCell.instr == 1 && cellsOf() != cells0;
                rb.proc->history.undo(); edb.refreshAll();
                const bool cUndo = ! sgb.instruments[0].asRecorded && cellsOf() == cells0;
                // C, used elsewhere: it waits for the choice; CLONE AND REMAP touches only this range
                load (1, false);
                const auto cells1 = cellsOf();
                bp.setWhat (1); bp.setInstrument (0); bp.setMode (2);
                bool listsOutside = false; for (const auto& l : bp.happens()) listsOutside = listsOutside || l.text.contains ("ALSO USED OUTSIDE");
                const bool waits = ! bp.canBounce (&why) && why.contains ("CHOOSE") && bp.cloneBtn.isVisible() && bp.everywhereBtn.isVisible() && ! bp.bounceBtn.isEnabled();
                bp.bounce(); pump (2);
                const bool nothingYet = cellsOf() == cells1 && bounceIn ("BOUNCE C") < 0;
                bp.cloneBtn.triggerClick(); settle();
                ok = bp.remap == 0 && bp.canBounce() && bp.applyLabel() == "BOUNCE (CLONE AND REMAP)";
                bp.bounce(); waitDone();
                const int sC = bounceIn ("BOUNCE C");
                const auto& b1 = sgb.blocks[1].at (0, 0);
                const bool cloneOk = ok && sC >= 2 && ! sgb.instruments[0].asRecorded && b1.instr == 1 && sgb.blocks[0].at (24, 0).instr == 1
                                     && sgb.instruments[(size_t) sC].eq.anyOn() && rb.proc->history.nextUndoLabel().startsWith ("BOUNCE (CLONE AND REMAP)");
                // CANCEL: nothing made
                load (0, false);
                const int uC = rb.proc->history.undoCount();
                bp.setWhat (1); bp.setInstrument (0); bp.setMode (0);
                bp.holdForTest->store (true); bp.bounce(); const bool wasRendering = bp.rendering(); bp.cancel(); bp.holdForTest->store (false); waitDone();
                const bool cancelOk = wasRendering && bounceIn ("BOUNCE A") < 0 && rb.proc->history.undoCount() == uC && edb.statusText.contains ("CANCELLED") && bp.ranOffMessageThread;
                // the highlighted notes, as BOUNCE always did; a group
                load (0, false);
                edb.pattern.selectRange (0, 15, 0, 0, 2, 0);   // (the highlight the dialog was opened on - BOUNCE THE HIGHLIGHTED NOTES reads it, as always)
                bp.setWhat (0); bp.setFx (3); bp.bounce(); waitDone();   // (CP18 review s6: rendered on its own thread now, like every bounce)
                const bool hiOk = bounceIn ("BOUNCE+FX T1-3") >= 2 && cellsOf() == cells0 && ! bp.isVisible() && bp.ranOffMessageThread;
                edb.getChoice().setVisible (false); pump (2);   // (what to do next with it - asked when it's in, as always)
                load (0, true);
                const auto cellsG = cellsOf();
                bp.setWhat (2); bp.setGroup (0); bp.bounce(); waitDone();
                const int sG = bounceIn ("BOUNCE G");
                const bool gOk = sG >= 2 && sgb.instruments[(size_t) sG].asRecorded && cellsOf() == cellsG;
                // (CP17 review s6) a hosted plug-in in the render: made, prepared and destroyed on the message thread, played only on the
                // render's own thread; while it renders the interface answers and CANCEL stops it (nothing made, the plug-in released)
                struct ProbeCounts { std::atomic<int> made { 0 }, madeOff { 0 }, prepared { 0 }, preparedOff { 0 }, destroyed { 0 }, destroyedOff { 0 }, procOff { 0 }, procOn { 0 }, alive { 0 }; };
                auto pc = std::make_shared<ProbeCounts>();
                struct ProbeFx : prv::Effect
                {
                    std::shared_ptr<ProbeCounts> c;
                    static bool onMsg() { return juce::MessageManager::existsAndIsCurrentThread(); }
                    explicit ProbeFx (std::shared_ptr<ProbeCounts> x) : c (std::move (x)) { ++c->alive; ++(onMsg() ? c->made : c->madeOff); }
                    ~ProbeFx() override { --c->alive; ++(onMsg() ? c->destroyed : c->destroyedOff); }
                    void prepare (double) override { ++(onMsg() ? c->prepared : c->preparedOff); }
                    void reset() override {}
                    void process (float* l, float* r, int n, const float*, double) override { ++(onMsg() ? c->procOn : c->procOff); for (int i = 0; i < n; ++i) { l[i] *= 0.5f; r[i] *= 0.5f; } }
                };
                auto withProbe = [&]
                {
                    rb.proc->withLock ([&] { auto& sl = sgb.mixer.inst[0][1]; sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "PRV PROBE"; sl.pluginName = "PROBE"; prv::fxid::ensure (sgb); });
                    bp.testPluginFactory = [pc] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<ProbeFx> (pc); };
                };
                load (0, false); withProbe();
                bp.setWhat (1); bp.setInstrument (0); bp.setMode (0); bp.bounce(); waitDone();
                const bool heldOk = bp.heldPlugins == 1 && bp.ranOffMessageThread && pc->made == 1 && pc->madeOff == 0 && pc->prepared >= 1 && pc->preparedOff == 0
                                    && pc->procOff > 0 && pc->procOn == 0 && pc->destroyed == 1 && pc->destroyedOff == 0 && pc->alive == 0 && bounceIn ("BOUNCE A") >= 2;
                load (0, false); withProbe();
                const int uP = rb.proc->history.undoCount(), madeBefore = pc->made;
                bp.setWhat (1); bp.setInstrument (0); bp.setMode (0);
                bp.holdForTest->store (true); bp.bounce();
                for (int i = 0; i < 20; ++i) pump (2);   // (the interface keeps running while it renders)
                const bool answering = bp.rendering() && bp.cancelBtn.isEnabled();
                bp.cancelBtn.triggerClick(); settle();
                bp.holdForTest->store (false); waitDone();
                const bool cancelHeldOk = answering && bounceIn ("BOUNCE A") < 0 && rb.proc->history.undoCount() == uP && edb.statusText.contains ("CANCELLED")
                                          && pc->made == madeBefore + 1 && pc->alive == 0 && pc->destroyedOff == 0;
                bp.testPluginFactory = nullptr;
                check (heldOk && cancelHeldOk, juce::String ("CP17 review s6: a hosted plug-in in a bounce - made ") + juce::String (pc->made.load()) + " / prepared / destroyed on the message thread ("
                       + (pc->madeOff == 0 && pc->preparedOff == 0 && pc->destroyedOff == 0 ? "yes" : "NO") + "), played only on the render's thread (" + juce::String (pc->procOff.load()) + " blocks there, "
                       + juce::String (pc->procOn.load()) + " on the message thread), released after " + (heldOk ? "yes" : "NO") + "; while it renders the interface answers and CANCEL stops it - nothing made, "
                       "the undo list untouched, the plug-in released " + (cancelHeldOk ? "yes" : "NO"));
                // (CP17 review s7) the song changing while it renders: an edit, an undo, a redo, another song loaded - nothing made or replaced,
                // the undo list only the user's own steps; closing the window while it renders: no crash, nothing left running
                auto changedWhile = [&] (int mode, std::function<void()> change, juce::String& why2)
                {
                    bp.setWhat (1); bp.setInstrument (0); bp.setMode (mode);
                    bp.holdForTest->store (true); bp.bounce();
                    const int before = rb.proc->history.undoCount();
                    change();
                    const int after = rb.proc->history.undoCount();
                    bp.holdForTest->store (false); waitDone();
                    const bool ok2 = bounceIn ("BOUNCE") < 0 && ! sgb.instruments[0].asRecorded && rb.proc->history.undoCount() == after && edb.statusText.contains ("SONG CHANGED");
                    why2 << (ok2 ? "" : " (steps " + juce::String (before) + " -> " + juce::String (after) + " -> " + juce::String (rb.proc->history.undoCount()) + ", " + edb.statusText + ")");
                    return ok2;
                };
                juce::String w2;
                load (0, false);
                const bool editA = changedWhile (0, [&] { rb.proc->history.block (0, "UI2 EDIT"); rb.proc->withLock ([&] { sgb.blocks[0].at (30, 3).note = 40; sgb.blocks[0].at (30, 3).instr = 2; }); }, w2);
                load (0, false);
                const bool editC = changedWhile (2, [&] { rb.proc->history.block (0, "UI2 EDIT"); rb.proc->withLock ([&] { sgb.blocks[0].at (24, 0).note = 25; sgb.blocks[0].at (24, 0).instr = 1; }); }, w2);
                load (0, false);
                rb.proc->history.block (0, "UI2 EDIT"); rb.proc->withLock ([&] { sgb.blocks[0].at (31, 3).note = 41; sgb.blocks[0].at (31, 3).instr = 2; });
                const bool undoW = changedWhile (2, [&] { rb.proc->history.undo(); edb.refreshAll(); }, w2);
                edb.askBounce(); bp.open (0, 0, 15, 0, 2, true, 0); pump (2);
                const bool redoW = changedWhile (0, [&] { rb.proc->history.redo(); edb.refreshAll(); }, w2);
                load (0, false);
                const bool loadW = changedWhile (2, [&] { auto other = prv::poc::bounceDemoSong (1); rb.proc->exchangeSong (*other); edb.refreshAll(); }, w2);
                bool closedOk = true;
                {
                    auto rc = std::make_unique<Rig> (22, 1440, 940);
                    auto s2 = prv::poc::bounceDemoSong (0); rc->proc->exchangeSong (*s2); rc->ed->refreshAll(); pump (3);
                    rc->ed->askBounce(); auto& bp2 = rc->ed->bouncePanel; bp2.open (0, 0, 15, 0, 2, true, 0);
                    bp2.testPluginFactory = [pc] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<ProbeFx> (pc); };
                    rc->proc->withLock ([&] { auto& sl = rc->proc->song.mixer.inst[0][1]; sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "PRV PROBE"; sl.pluginName = "PROBE"; });
                    bp2.setWhat (1); bp2.setInstrument (0); bp2.setMode (0); bp2.holdForTest->store (true); bp2.bounce();
                    closedOk = bp2.rendering();
                    const double t0 = juce::Time::getMillisecondCounterHiRes();
                    rc.reset();   // (the window closed while it renders)
                    closedOk = closedOk && juce::Time::getMillisecondCounterHiRes() - t0 < 5000.0 && pc->alive == 0 && pc->destroyedOff == 0;
                }
                check (editA && editC && undoW && redoW && loadW && closedOk, juce::String ("CP17 review s7: the song changed while a bounce rendered - an edit (A ") + (editA ? "yes" : "NO")
                       + ", C " + (editC ? "yes" : "NO") + "), an undo " + (undoW ? "yes" : "NO") + ", a redo " + (redoW ? "yes" : "NO") + ", another song loaded " + (loadW ? "yes" : "NO")
                       + ": nothing made or replaced, the undo list only the user's steps; the window closed while rendering: stopped, nothing left " + (closedOk ? "yes" : "NO") + w2);
                // (CP18 review s6) the older entries - the highlighted notes' right-click BOUNCE and RESAMPLE - render in the dialog too: on their
                // own thread with a hosted plug-in made and released on the message thread; the interface answers; CANCEL makes nothing and leaves
                // the undo list; done: the new instrument as always (and what to do next asked); a second start while one renders refused
                bool oldPaths = true; juce::String wOld;
                {
                    load (0, false); bp.setVisible (false); withProbe();
                    edb.pattern.selectRange (0, 15, 0, 0, 2, 0);
                    const int u = rb.proc->history.undoCount(), m0 = pc->made.load(), on0 = pc->procOn.load();
                    bp.holdForTest->store (true);
                    const bool started = edb.bounceSelection (3);
                    for (int i = 0; i < 20; ++i) pump (2);
                    const bool answering = started && bp.isVisible() && bp.rendering() && bp.cancelBtn.isEnabled();
                    const bool second = ! edb.bounceSelection (1) && edb.statusText.contains ("RENDERING") && ! edb.resampleChop();   // (never two at once)
                    bp.cancelBtn.triggerClick(); settle(); bp.holdForTest->store (false); waitDone();
                    const bool cancelled = bounceIn ("BOUNCE+FX") < 0 && rb.proc->history.undoCount() == u && edb.statusText.contains ("CANCELLED") && pc->alive == 0;
                    edb.bounceSelection (3); waitDone();
                    const bool made = bounceIn ("BOUNCE+FX T1-3") >= 2 && rb.proc->history.undoCount() == u + 1 && bp.ranOffMessageThread && edb.getChoice().isVisible()
                                      && pc->made.load() == m0 + 2 && pc->madeOff == 0 && pc->destroyedOff == 0 && pc->procOn.load() == on0 && pc->alive == 0;
                    edb.getChoice().setVisible (false); pump (1);
                    // RESAMPLE: the same, then sliced
                    const int u2 = rb.proc->history.undoCount();
                    bp.holdForTest->store (true); const bool rs = edb.resampleChop(); pump (5);
                    const bool rsAnswering = rs && bp.rendering();
                    bp.cancel(); bp.holdForTest->store (false); waitDone();
                    const bool rsCancelled = rb.proc->history.undoCount() == u2 && bounceIn ("RESAMPLE") < 0;
                    edb.resampleChop(); waitDone();
                    const int rsSlot = bounceIn ("RESAMPLE B000");
                    const bool rsMade = rsSlot >= 2 && ! sgb.instruments[(size_t) rsSlot].slices.empty() && sgb.instruments[(size_t) rsSlot].sliceKeys && rb.proc->history.undoCount() == u2 + 1 && bp.ranOffMessageThread;
                    bp.testPluginFactory = nullptr;
                    oldPaths = answering && second && cancelled && made && rsAnswering && rsCancelled && rsMade;
                    wOld << " (answering " << (answering ? 1 : 0) << ", second refused " << (second ? 1 : 0) << ", cancelled " << (cancelled ? 1 : 0) << ", made " << (made ? 1 : 0)
                         << ", resample answering " << (rsAnswering ? 1 : 0) << " cancelled " << (rsCancelled ? 1 : 0) << " made " << (rsMade ? 1 : 0) << ")";
                }
                check (oldPaths, juce::String ("CP18 review s6: the highlighted notes' BOUNCE and RESAMPLE render on their own thread in the dialog - the interface answers, a second start refused, "
                       "CANCEL makes nothing and leaves the undo list, done: the new instrument in one undo step, the plug-in made / released on the message thread, never played there ") + (oldPaths ? "yes" : "NO") + wOld);
                // (CP18 review s7) a plug-in the render needs that can't be loaded: nothing starts until the user chooses BOUNCE ANYWAY - INCOMPLETE,
                // and then the result says so in its name and the status; Mode C never replaces without it; one that the range doesn't need (another
                // track's) can't stop it; audio a plug-in broke, or silence, is never taken in
                bool safeguards = true; juce::String wSafe;
                {
                    struct NanFx : prv::Effect { void prepare (double) override {} void reset() override {}
                                                 void process (float* l, float* r, int n, const float*, double) override { for (int i = 0; i < n; ++i) l[i] = r[i] = std::numeric_limits<float>::quiet_NaN(); } };
                    struct MuteFx : prv::Effect { void prepare (double) override {} void reset() override {}
                                                  void process (float* l, float* r, int n, const float*, double) override { for (int i = 0; i < n; ++i) l[i] = r[i] = 0.0f; } };
                    auto put = [&] (prv::FxSlot& sl, const char* key) { sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = key; sl.pluginName = key; };
                    // missing (instrument 0's insert): highlighted, ALL FX
                    load (0, false); bp.setVisible (false);
                    rb.proc->withLock ([&] { put (sgb.mixer.inst[0][1], "GONE"); prv::fxid::ensure (sgb); });
                    bp.testPluginFactory = [] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return nullptr; };
                    edb.pattern.selectRange (0, 15, 0, 0, 2, 0);
                    const int u = rb.proc->history.undoCount();
                    const bool held = ! edb.bounceSelection (3) && ! bp.jobPending() && bp.missingPlugins.size() == 1 && bp.anywayBtn.isVisible()
                                      && edb.statusText.contains ("NOT STARTED") && edb.statusText.contains ("GONE") && rb.proc->history.undoCount() == u;
                    bp.anywayBtn.triggerClick(); settle(); waitDone();
                    const int inc = bounceIn ("INCOMPLETE T1-3");
                    const bool anyway = inc >= 2 && edb.statusText.contains ("INCOMPLETE") && edb.statusText.contains ("GONE") && rb.proc->history.undoCount() == u + 1;
                    edb.getChoice().setVisible (false); pump (1);
                    // Mode C when what it renders can't load - the instrument a hosted synth that isn't installed (C renders its raw sound; its
                    // inserts stay live on the slot, so a missing insert isn't C's to lose): refused, nothing changed, no BOUNCE ANYWAY
                    load (0, false);
                    rb.proc->withLock ([&] { auto& in = sgb.instruments[0]; in.plugin = true; in.pluginKey = "GONE SYNTH"; in.pluginName = "GONE SYNTH"; });
                    const auto cellsC = cellsOf(); const int uC = rb.proc->history.undoCount();
                    bp.setWhat (1); bp.setInstrument (0); bp.setMode (2); bp.bounce(); pump (2);
                    const bool cRefused = ! bp.jobPending() && edb.statusText.contains ("NOT REPLACED") && edb.statusText.contains ("GONE SYNTH") && ! bp.anywayBtn.isVisible()
                                          && cellsOf() == cellsC && rb.proc->history.undoCount() == uC && ! sgb.instruments[0].asRecorded;
                    // a plug-in on a track the range doesn't play (track 8): not needed - the bounce goes ahead without asking
                    load (0, false);
                    rb.proc->withLock ([&] { sgb.mixer.inst[0][1] = prv::FxSlot {}; put (sgb.mixer.ch[7].inserts[0], "GONE"); prv::fxid::ensure (sgb); });
                    bp.setWhat (1); bp.setInstrument (0); bp.setMode (0); bp.bounce(); waitDone();
                    const bool unrelatedFine = bp.missingPlugins.empty() && bounceIn ("BOUNCE A") >= 2;
                    // broken audio (NaN) and silence from the instrument's insert: nothing made
                    load (0, false);
                    rb.proc->withLock ([&] { put (sgb.mixer.inst[0][1], "NAN"); prv::fxid::ensure (sgb); });
                    bp.testPluginFactory = [] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<NanFx>(); };
                    const int uN = rb.proc->history.undoCount();
                    bp.setWhat (1); bp.setInstrument (0); bp.setMode (0); bp.bounce(); waitDone();
                    // (a NaN may come out of the chain as NaN - BROKEN AUDIO - or flattened to silence on its way - SILENT: either way, refused)
                    const bool nanRefused = bounceIn ("BOUNCE A") < 0 && (edb.statusText.contains ("BROKEN AUDIO") || edb.statusText.contains ("SILENT")) && rb.proc->history.undoCount() == uN;
                    wSafe << " [NaN: " << edb.statusText.upToFirstOccurrenceOf (" -", false, false) << "]";
                    load (0, false);
                    rb.proc->withLock ([&] { put (sgb.mixer.inst[0][1], "MUTE"); prv::fxid::ensure (sgb); });
                    bp.testPluginFactory = [] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<MuteFx>(); };
                    bp.setWhat (1); bp.setInstrument (0); bp.setMode (0); bp.bounce(); waitDone();
                    const bool silentRefused = bounceIn ("BOUNCE A") < 0 && edb.statusText.contains ("SILENT") && rb.proc->history.undoCount() == uN;
                    bp.testPluginFactory = nullptr;
                    rb.proc->withLock ([&] { sgb.mixer.inst[0][1] = prv::FxSlot {}; sgb.mixer.ch[7].inserts[0] = prv::FxSlot {}; });
                    safeguards = held && anyway && cRefused && unrelatedFine && nanRefused && silentRefused;
                    wSafe << " (held " << (held ? 1 : 0) << ", anyway " << (anyway ? 1 : 0) << ", C refused " << (cRefused ? 1 : 0) << ", unrelated fine " << (unrelatedFine ? 1 : 0)
                          << ", NaN refused " << (nanRefused ? 1 : 0) << ", silence refused " << (silentRefused ? 1 : 0) << ")";
                }
                check (safeguards, juce::String ("CP18 review s7: a needed plug-in that can't load - nothing starts until BOUNCE ANYWAY - INCOMPLETE, then the result named and said INCOMPLETE; "
                       "Mode C refused without it; a plug-in the range doesn't need can't stop it; broken audio (NaN) and silence never taken in ") + (safeguards ? "yes" : "NO") + wSafe);
                // (CP18 review s8) the races: CANCEL after the thread finished but before the result is taken in (the timer not yet run) - nothing
                // made; the settings frozen with the job (the mode changed on the panel while it rendered - the result still mode A); the dialog
                // opened again while one renders keeps it as it is
                bool races = true; juce::String wRace;
                {
                    load (0, false);
                    const int u = rb.proc->history.undoCount();
                    bp.setWhat (1); bp.setInstrument (0); bp.setMode (0); bp.bounce();
                    const double t0 = juce::Time::getMillisecondCounterHiRes();
                    while (bp.rendering() && juce::Time::getMillisecondCounterHiRes() - t0 < 20000.0) juce::Thread::sleep (2);   // (no message loop: the result can't be taken in)
                    const bool finishedNotIn = ! bp.rendering() && bp.jobPending();
                    bp.cancel(); waitDone();
                    const bool lateCancel = finishedNotIn && bounceIn ("BOUNCE A") < 0 && rb.proc->history.undoCount() == u && edb.statusText.contains ("CANCELLED");
                    load (0, false);
                    bp.setWhat (1); bp.setInstrument (0); bp.setMode (0);
                    bp.holdForTest->store (true); bp.bounce();
                    bp.mode = 2; bp.remap = 1;   // (the panel's settings changed under it - the job keeps its own)
                    edb.askBounce(); pump (2);
                    const bool kept = bp.jobPending() && bp.isVisible() && edb.statusText.contains ("RENDERING");
                    bp.holdForTest->store (false); waitDone();
                    const bool frozenA = bounceIn ("BOUNCE A") >= 2 && ! sgb.instruments[0].asRecorded && rb.proc->history.nextUndoLabel().startsWith ("BOUNCE ");
                    races = lateCancel && kept && frozenA;
                    wRace << " (late cancel " << (lateCancel ? 1 : 0) << ", reopen keeps it " << (kept ? 1 : 0) << ", frozen mode A " << (frozenA ? 1 : 0) << ")";
                }
                check (races, juce::String ("CP18 review s8: CANCEL after the render ended but before it was taken in - nothing made; opening BOUNCE again while one renders keeps it; "
                       "the job's settings frozen (changed on the panel while it rendered: still mode A) ") + (races ? "yes" : "NO") + wRace);
                // (CP17 review s9) RENDER WAV's THE HIGHLIGHTED RANGE: the highlighted lines and tracks as a WAV per track (and the groups,
                // returns and master), lined up and one length at the rate and bit depth chosen, into a new folder; a hosted plug-in made and
                // released on the message thread and played on the render's thread; CANCEL writes nothing; a second export never overwrites the
                // first; the song, the pattern and the undo list unchanged
                {
                    load (0, false); bp.setVisible (false);
                    auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ui2_range_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
                    tmp.createDirectory();
                    rb.proc->withLock ([&] { auto& sl = sgb.mixer.inst[0][1]; sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "PRV PROBE"; sl.pluginName = "PROBE"; prv::fxid::ensure (sgb); });
                    edb.pattern.selectRange (0, 15, 0, 0, 2, 0);
                    edb.askRangeExport(); pump (2);
                    auto& rp = edb.rangePanel;
                    auto waitRange = [&] { waitUntil ([&] { return ! rp.jobPending(); }); pump (3); };   // (CP20 review s3: by the clock)
                    rp.testPluginFactory = [pc] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<ProbeFx> (pc); };
                    rp.setBase (tmp.getChildFile ("part.wav"));
                    const auto planned = rp.filesToWrite();
                    const bool listed = rp.isVisible() && planned.contains ("00 LANES GUIDE.txt") && planned.size() >= 3 && rp.folder().getFileName() == "part LANES" && rp.exportBtn.isEnabled();
                    rp.setRate (2); rp.setBits (1);
                    const auto bytes0 = prv::writeSong (sgb); const auto cells0r = cellsOf(); const int u0 = rb.proc->history.undoCount();
                    const int made0 = pc->made, destroyed0 = pc->destroyed, procOff0 = pc->procOff, procOn0 = pc->procOn;
                    // CANCEL while it renders: nothing written, the interface answering
                    rp.holdForTest->store (true); rp.exportNow();
                    for (int i = 0; i < 20; ++i) pump (2);
                    const bool answeringR = rp.rendering() && rp.cancelBtn.isEnabled() && ! rp.exportBtn.isEnabled() && ! rp.rateBtn[0].isEnabled();
                    rp.cancelBtn.triggerClick(); settle();
                    rp.holdForTest->store (false); waitRange();
                    const bool cancelledR = answeringR && ! tmp.getChildFile ("part LANES").exists() && edb.statusText.contains ("CANCELLED") && rp.isVisible()
                                            && pc->alive == 0 && pc->destroyedOff == 0;
                    // EXPORT: the files, all 48000 Hz 24-bit and one length, the guide; the plug-in's lifecycle on the message thread
                    rp.exportNow(); waitRange();
                    const auto dir1 = tmp.getChildFile ("part LANES");
                    juce::AudioFormatManager fm; fm.registerBasicFormats();
                    int wavs = 0, rateOk = 0, bitsOk = 0; juce::int64 len0 = -1; bool oneLength = true;
                    for (const auto& f : dir1.findChildFiles (juce::File::findFiles, false, "*.wav"))
                    {
                        ++wavs;
                        if (std::unique_ptr<juce::AudioFormatReader> rd { fm.createReaderFor (f) })
                        {
                            rateOk += rd->sampleRate == 48000.0 ? 1 : 0; bitsOk += rd->bitsPerSample == 24 ? 1 : 0;
                            if (len0 < 0) len0 = rd->lengthInSamples; else oneLength = oneLength && rd->lengthInSamples == len0;
                        }
                    }
                    const auto guide = dir1.getChildFile ("00 LANES GUIDE.txt").loadFileAsString();
                    const bool exported = dir1.isDirectory() && wavs == planned.size() - 1 && rateOk == wavs && bitsOk == wavs && oneLength && len0 > 0
                                          && guide.contains ("TWISTED TRACKER LANES") && guide.contains ("48000 HZ, 24-BIT") && edb.statusText.contains ("EXPORTED") && ! rp.isVisible();
                    const bool lifecycleR = pc->made == made0 + 2 && pc->madeOff == 0 && pc->preparedOff == 0 && pc->destroyed == destroyed0 + 2 && pc->destroyedOff == 0
                                            && pc->alive == 0 && pc->procOff > procOff0 && pc->procOn == procOn0;
                    // again: a new folder, the first untouched
                    const auto firstNames = [&] { juce::StringArray n; for (const auto& f : dir1.findChildFiles (juce::File::findFiles, false)) n.add (f.getFileName() + ":" + juce::String (f.getSize())); n.sort (false); return n; };
                    const auto before1 = firstNames();
                    edb.askRangeExport(); pump (2); rp.setBase (tmp.getChildFile ("part.wav"));
                    const bool second = rp.folder().getFileName() == "part LANES 2";
                    rp.exportNow(); waitRange();
                    const bool noOverwrite = second && tmp.getChildFile ("part LANES 2").getChildFile ("00 LANES GUIDE.txt").existsAsFile() && firstNames() == before1;
                    const bool unchangedR = prv::writeSong (sgb) == bytes0 && cellsOf() == cells0r && rb.proc->history.undoCount() == u0;
                    rp.testPluginFactory = nullptr;
                    tmp.deleteRecursively();
                    check (listed && cancelledR && exported && lifecycleR && noOverwrite && unchangedR,
                           juce::String ("CP17 review s9: RENDER WAV - THE HIGHLIGHTED RANGE lists its files and a new folder ") + (listed ? "yes" : "NO")
                           + "; CANCEL while rendering writes nothing, the interface answering " + (cancelledR ? "yes" : "NO") + "; EXPORT writes " + juce::String (wavs)
                           + " WAVs (48000 Hz " + juce::String (rateOk) + ", 24-bit " + juce::String (bitsOk) + ", one length " + (oneLength ? "yes" : "NO") + ") and the guide " + (exported ? "yes" : "NO")
                           + "; the hosted plug-in made / released on the message thread, played on the render's " + (lifecycleR ? "yes" : "NO")
                           + "; again: a new folder, the first untouched " + (noOverwrite ? "yes" : "NO") + "; the song, pattern and undo list unchanged " + (unchangedR ? "yes" : "NO"));
                }
                // (CP18 review s7 / s9) the range export: a needed plug-in that can't load - nothing written until EXPORT ANYWAY - INCOMPLETE, then
                // the guide and the report say so; the report says whether the mix files make MASTER exactly
                {
                    load (0, false); bp.setVisible (false);
                    auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ui2_range18_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
                    tmp.createDirectory();
                    rb.proc->withLock ([&] { auto& sl = sgb.mixer.inst[0][1]; sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "GONE"; sl.pluginName = "GONE"; prv::fxid::ensure (sgb); });
                    edb.pattern.selectRange (0, 15, 0, 0, 2, 0);
                    edb.askRangeExport(); pump (2);
                    auto& rp = edb.rangePanel;
                    rp.testPluginFactory = [] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return nullptr; };
                    rp.setBase (tmp.getChildFile ("part.wav"));
                    rp.exportNow(); pump (2);
                    const bool held = ! rp.jobPending() && rp.missing.contains ("GONE") && rp.anywayBtn.isVisible() && edb.statusText.contains ("NOT STARTED") && ! tmp.getChildFile ("part LANES").exists();
                    rp.anywayBtn.triggerClick(); settle();
                    waitUntil ([&] { return ! rp.jobPending(); });
                    pump (3);
                    const auto guide = tmp.getChildFile ("part LANES").getChildFile ("00 LANES GUIDE.txt").loadFileAsString();
                    const bool anyway = guide.startsWith ("WARNING - INCOMPLETE: GONE") && rp.lastReport.contains ("INCOMPLETE") && rp.lastReport.contains ("GONE")
                                        && (rp.lastReport.contains ("EXACTLY") || rp.lastReport.contains ("MASTER IS THE MIX")) && (guide.contains ("EXACT") || guide.contains ("MASTER IS THE MIX"));
                    rp.testPluginFactory = nullptr;
                    rb.proc->withLock ([&] { sgb.mixer.inst[0][1] = prv::FxSlot {}; });
                    tmp.deleteRecursively();
                    check (held && anyway, juce::String ("CP18 review s7 / s9: RANGE EXPORT - a needed plug-in that can't load: nothing written until EXPORT ANYWAY - INCOMPLETE ") + (held ? "yes" : "NO")
                           + "; then the guide opens with the warning and the report says INCOMPLETE and whether the mix files make MASTER exactly " + (anyway ? "yes" : "NO") + " (" + rp.lastReport + ")");
                }
                // (CP19 review s2 / s3) the render workers' lifecycle under fault injection: a probe plug-in ("STUCK FX") whose blocks stall until
                // this test releases it (at most 30 s each, so nothing can hang for good), or run slowly. Never a killed thread, never a plug-in
                // freed under its thread, "cancelled" said only once it has stopped, one render at a time, the song / files / undo list kept
                {
                    namespace ui = prv::ui;
                    const double stuckWas = ui::RenderJob::stuckAfter, slowWas = ui::RenderJob::slowAfter;
                    ui::RenderJob::stuckAfter = 0.3; ui::RenderJob::slowAfter = 0.6;   // (the same checks, sooner)
                    struct StallCounts { std::atomic<bool> open { true }; std::atomic<int> slowMs { 0 }, entered { 0 }, inside { 0 }, alive { 0 }, made { 0 }, destroyed { 0 },
                                         destroyedOff { 0 }, freedWhileInside { 0 }; std::atomic<double> lastOut { 0.0 }, freedAt { 0.0 }; };
                    auto sc = std::make_shared<StallCounts>();
                    struct StallFx : prv::Effect
                    {
                        std::shared_ptr<StallCounts> c;
                        static double now() { return juce::Time::getMillisecondCounterHiRes(); }
                        explicit StallFx (std::shared_ptr<StallCounts> x) : c (std::move (x)) { ++c->alive; ++c->made; }
                        ~StallFx() override
                        {
                            if (c->inside.load() != 0) ++c->freedWhileInside;
                            c->freedAt = now();
                            --c->alive; ++(juce::MessageManager::existsAndIsCurrentThread() ? c->destroyed : c->destroyedOff);
                        }
                        void prepare (double) override {}
                        void reset() override {}
                        void process (float* l, float* r, int n, const float*, double) override
                        {
                            ++c->inside; ++c->entered;
                            const double t0 = now();
                            while (! c->open.load() && now() - t0 < 30000.0) juce::Thread::sleep (1);   // (stalled until released - never for good)
                            if (const int ms = c->slowMs.load(); ms > 0) juce::Thread::sleep (ms);
                            for (int i = 0; i < n; ++i) { l[i] *= 0.5f; r[i] *= 0.5f; }
                            c->lastOut = now(); --c->inside;
                        }
                    };
                    auto stallFactory = [sc] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<StallFx> (sc); };
                    auto withStall = [&] (prv::Song& sg) { auto& sl = sg.mixer.inst[0][1]; sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "PRV STUCK"; sl.pluginName = "STUCK FX"; prv::fxid::ensure (sg); };
                    auto pumpFor = [&] (double ms, double* worst = nullptr)   // (real time, the message loop running; the longest single turn kept)
                    {
                        const double end = juce::Time::getMillisecondCounterHiRes() + ms;
                        while (juce::Time::getMillisecondCounterHiRes() < end)
                        {
                            const double a = juce::Time::getMillisecondCounterHiRes();
                            pump (1);
                            if (worst != nullptr) *worst = std::max (*worst, juce::Time::getMillisecondCounterHiRes() - a);
                            juce::Thread::sleep (2);
                        }
                    };
                    auto waitInside = [&] { return waitUntil ([&] { return sc->entered.load() > 0; }, 5000.0); };
                    auto loadStall = [&]
                    {
                        load (0, false); rb.proc->withLock ([&] { withStall (sgb); });
                        bp.testPluginFactory = stallFactory;
                        bp.setWhat (1); bp.setInstrument (0); bp.setMode (0);
                        sc->entered = 0; sc->slowMs = 0;
                    };
                    juce::String wl;
                    // 1. a normal render completes - its plug-in made and destroyed on the message thread, no render left
                    loadStall(); sc->open = true;
                    const int made1 = sc->made;
                    bp.bounce(); waitDone();
                    const bool t1 = bounceIn ("BOUNCE A") >= 2 && sc->made == made1 + 1 && sc->alive == 0 && sc->destroyedOff == 0 && ui::RenderJob::live() == 0 && bp.ranOffMessageThread;
                    wl << " 1:" << (t1 ? "ok" : "NO");
                    // 2 + 6 + 10. CANCEL while the plug-in is stuck inside a block: "stopping", never "cancelled", until it has; then named as not
                    // responding (in the dialog's footer and the status line); every other render refused meanwhile - another bounce, the
                    // highlighted notes, RESAMPLE, a range export, RENDER WAV; the interface answering throughout; released: nothing made, the song,
                    // its undo list and the files as they were, the plug-in destroyed on the message thread only after its thread left it
                    loadStall(); sc->open = false;
                    const auto bytes2 = prv::writeSong (sgb); const int u2 = rb.proc->history.undoCount();
                    bp.bounce();
                    const bool in2 = waitInside();
                    bp.cancel(); pump (2);
                    const bool notClaimed = bp.rendering() && edb.statusText.contains ("STOPPING") && ! edb.statusText.contains ("CANCELLED") && bp.cancelBtn.getButtonText() == "CLOSE";
                    double worst2 = 0.0;
                    pumpFor (700.0, &worst2);   // (the interface's turns measured while it is stuck)
                    waitUntil ([&] { return edb.statusText.contains ("ISN'T RESPONDING"); }, 5000.0);   // (CP20 review s3: the panel's timer says it - waited for, by the clock)
                    bool amber2 = false;
                    const bool named = edb.statusText.contains ("ISN'T RESPONDING") && edb.statusText.contains ("STUCK FX") && bp.rendering()
                                       && bp.renderFooter (amber2).contains ("STUCK FX") && amber2;
                    auto tmp6 = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ui2_cp20_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
                    tmp6.createDirectory();
                    bp.bounce();
                    const bool refBounce = edb.statusText.contains ("HASN'T STOPPED") && edb.statusText.contains ("STUCK FX");
                    edb.pattern.selectRange (0, 15, 0, 0, 2, 0);
                    const bool refHigh = ! edb.bounceSelection (3) && edb.statusText.contains ("NOT STARTED");
                    const bool refResample = ! edb.resampleChop() && edb.statusText.contains ("NOT STARTED");
                    auto& rpx = edb.rangePanel;
                    edb.askRangeExport(); pump (2);
                    rpx.setBase (tmp6.getChildFile ("x.wav")); rpx.exportNow(); pump (2);
                    const bool refRange = ! rpx.jobPending() && edb.statusText.contains ("NOT STARTED") && ! tmp6.getChildFile ("x LANES").exists();
                    rpx.cancel(); pump (2);
                    edb.renderTo (tmp6.getChildFile ("song.wav"), false);
                    const bool refWav = edb.statusText.contains ("NOT RENDERED") && ! tmp6.getChildFile ("song.wav").exists();
                    const bool stillKept = sc->alive == 1 && sc->freedWhileInside == 0 && bp.jobPending();
                    ui::RenderJob::stuckAfter = 1000.0;   // (planted: not yet stuck long enough - the same check must then say nothing)
                    bool amberP = true; const bool plantedQuiet = ! bp.renderFooter (amberP).contains ("ISN'T RESPONDING") && ! amberP;
                    ui::RenderJob::stuckAfter = 0.3;
                    edb.askBounce(); pump (2);   // (the dialog shown again as it is)
                    sc->open = true; waitDone();
                    const bool after2 = edb.statusText.contains ("BOUNCE CANCELLED - NOTHING MADE") && bounceIn ("BOUNCE A") < 0 && prv::writeSong (sgb) == bytes2
                                        && rb.proc->history.undoCount() == u2 && sc->alive == 0 && sc->destroyedOff == 0 && sc->freedWhileInside == 0
                                        && sc->freedAt.load() >= sc->lastOut.load() && ui::RenderJob::live() == 0;
                    const bool t2 = in2 && notClaimed && named && stillKept && after2 && worst2 < 250.0;
                    const bool t6 = refBounce && refHigh && refResample && refRange && refWav;
                    wl << " 2:" << (t2 ? "ok" : "NO") << "(in " << (int) in2 << " notClaimed " << (int) notClaimed << " named " << (int) named << " kept " << (int) stillKept << " after " << (int) after2
                       << " worst turn " << juce::String (worst2, 1) << " ms) 6:" << (t6 ? "ok" : "NO") << "(" << (int) refBounce << (int) refHigh << (int) refResample << (int) refRange << (int) refWav << ") planted quiet " << (int) plantedQuiet;
                    // 4. a deliberately slow plug-in (4 ms a block): the render completes, the interface answering; CANCEL in the middle stops it
                    // within a few blocks - nothing made
                    loadStall(); sc->open = true; sc->slowMs = 4;
                    double worst4 = 0.0;
                    bp.bounce(); pumpFor (150.0, &worst4);
                    const bool slowGoing = bp.rendering();
                    bp.cancel();
                    const double c0 = juce::Time::getMillisecondCounterHiRes();
                    while (bp.rendering() && juce::Time::getMillisecondCounterHiRes() - c0 < 3000.0) { juce::Thread::sleep (1); pump (1); }
                    const double stopMs = juce::Time::getMillisecondCounterHiRes() - c0;
                    waitDone();
                    const bool slowCancel = slowGoing && stopMs < 500.0 && bounceIn ("BOUNCE A") < 0 && edb.statusText.contains ("CANCELLED") && sc->alive == 0;
                    loadStall(); sc->open = true; sc->slowMs = 1;
                    bp.bounce(); waitDone();
                    const bool slowDone = bounceIn ("BOUNCE A") >= 2 && sc->alive == 0;
                    const bool t4 = slowCancel && slowDone && worst4 < 250.0;
                    wl << " 4:" << (t4 ? "ok" : "NO") << "(stopped in " << juce::String ((int) stopMs) << " ms, done " << (int) slowDone << ")";
                    // 3. late CANCEL - the export written but not yet taken in: the folder it made goes, "nothing written" true; a folder that was
                    // there before (and its file) untouched. (The bounce's late CANCEL: CP18 review s8 above)
                    load (0, false); bp.setVisible (false);
                    rb.proc->withLock ([&] { withStall (sgb); });
                    sc->open = true; sc->slowMs = 0;
                    auto tmp3 = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ui2_cp20l_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)));
                    tmp3.createDirectory();
                    tmp3.getChildFile ("part LANES").createDirectory(); tmp3.getChildFile ("part LANES").getChildFile ("keep.txt").replaceWithText ("mine");
                    edb.pattern.selectRange (0, 15, 0, 0, 2, 0);
                    edb.askRangeExport(); pump (2);
                    auto& rp3 = edb.rangePanel;
                    rp3.testPluginFactory = stallFactory;
                    rp3.setBase (tmp3.getChildFile ("part.wav"));
                    const auto newDir = rp3.folder();
                    rp3.exportNow();
                    const double l0 = juce::Time::getMillisecondCounterHiRes();
                    while (rp3.rendering() && juce::Time::getMillisecondCounterHiRes() - l0 < 30000.0) juce::Thread::sleep (2);   // (no message loop: not taken in)
                    const bool writtenNotIn = ! rp3.rendering() && rp3.jobPending() && newDir.isDirectory();
                    rp3.cancel();
                    waitUntil ([&] { return ! rp3.jobPending(); });
                    pump (3);
                    const bool t3 = writtenNotIn && newDir != tmp3.getChildFile ("part LANES") && ! newDir.exists() && edb.statusText.contains ("EXPORT CANCELLED - NOTHING WRITTEN")
                                    && tmp3.getChildFile ("part LANES").getChildFile ("keep.txt").loadFileAsString() == "mine" && sc->alive == 0;
                    wl << " 3:" << (t3 ? "ok" : "NO");
                    // 7. RENDER THE RANGE opened again while its export runs (stalled): the export kept - not dropped, not doubled, its folder the
                    // same; released: it completes and reports
                    sc->open = false; sc->entered = 0;
                    rp3.setBase (tmp3.getChildFile ("again.wav"));
                    const auto dir7 = rp3.folder();
                    rp3.exportNow();
                    const bool in7 = waitInside();
                    edb.askRangeExport(); pump (2);
                    rp3.open (0, 0, 3, 0, 0, tmp3.getChildFile ("other.wav")); pump (2);
                    const bool kept7 = rp3.rendering() && rp3.isVisible() && rp3.folder() == dir7 && sc->alive == 1 && edb.statusText.contains ("RENDERING");
                    sc->open = true;
                    waitUntil ([&] { return ! rp3.jobPending(); });
                    pump (3);
                    const bool t7 = in7 && kept7 && rp3.lastReport.startsWith ("EXPORTED") && dir7.getChildFile ("00 LANES GUIDE.txt").existsAsFile() && sc->alive == 0 && ui::RenderJob::live() == 0;
                    wl << " 7:" << (t7 ? "ok" : "NO");
                    rp3.testPluginFactory = nullptr;
                    // 5 + 8 + 9. closing: CANCEL again while it stops closes the dialog - it is cleared up by itself; the window closing while the
                    // plug-in is stuck: the editor goes at once (a bounded wait, never a killed thread), the render kept with its plug-in alive (never
                    // freed under it), then destroyed on the message thread when released - before the processor goes. Quitting: a render is asked
                    // to stop and the quit waits; a stuck plug-in is named and only then does quitting again quit at once
                    loadStall(); sc->open = false;
                    bp.bounce(); waitInside();
                    bp.cancel(); pump (2); bp.cancel(); pump (2);
                    const bool closedWhileStopping = ! bp.isVisible() && bp.jobPending() && edb.statusText.contains ("STILL STOPPING");
                    sc->open = true; waitDone();
                    const bool clearedHidden = ! bp.jobPending() && bounceIn ("BOUNCE A") < 0 && sc->alive == 0;
                    bool windowOk = false, keptOk = false, orderOk = false;
                    double closeMs = 0.0;
                    {
                        auto rc = std::make_unique<Rig> (22, 1440, 940);
                        auto s5 = prv::poc::bounceDemoSong (0); withStall (*s5); rc->proc->exchangeSong (*s5); rc->ed->refreshAll(); pump (3);
                        rc->ed->askBounce(); auto& bp5 = rc->ed->bouncePanel; bp5.open (0, 0, 15, 0, 2, true, 0);
                        bp5.testPluginFactory = stallFactory;
                        bp5.setWhat (1); bp5.setInstrument (0); bp5.setMode (0);
                        sc->open = false; sc->entered = 0;
                        bp5.bounce(); waitInside();
                        const double t0 = juce::Time::getMillisecondCounterHiRes();
                        rc->ed.reset();   // (the window closed while its plug-in is stuck)
                        closeMs = juce::Time::getMillisecondCounterHiRes() - t0;
                        windowOk = closeMs < 1000.0;
                        keptOk = ui::RenderJob::kept() == 1 && ui::RenderJob::running() == 1 && sc->alive == 1 && sc->freedWhileInside == 0;
                        sc->open = true;
                        waitUntil ([&] { return ui::RenderJob::kept() == 0; }, 5000.0);
                        orderOk = ui::RenderJob::kept() == 0 && ui::RenderJob::live() == 0 && sc->alive == 0 && sc->destroyedOff == 0 && sc->freedWhileInside == 0
                                  && sc->freedAt.load() >= sc->lastOut.load();
                        ui::RenderJob::collect();
                        rc.reset();   // (the processor after its renders)
                    }
                    // quitting (QuitWait - the app's steps): a slow render asked to stop, quit as soon as it has
                    loadStall(); sc->open = true; sc->slowMs = 4;
                    bp.bounce(); pumpFor (60.0);
                    ui::QuitWait qw; juce::String say;
                    const bool qWaits = qw.request (say) == ui::QuitWait::Step::Wait && say.contains ("STOPPING THE RENDER");
                    bool qNow = false;
                    qNow = waitUntil ([&] { juce::String s2; return qw.poll (s2) == ui::QuitWait::Step::QuitNow; }, 3000.0);
                    waitDone();
                    const bool qNothing = qNow && bounceIn ("BOUNCE A") < 0 && sc->alive == 0;
                    // ... a stuck one: waits, says so by name, and only then does quitting again quit at once; released: quit goes ahead normally
                    loadStall(); sc->open = false;
                    bp.bounce(); waitInside();
                    ui::QuitWait qs; juce::String say2, said;
                    const bool sWaits = qs.request (say2) == ui::QuitWait::Step::Wait;
                    juce::String sayEarly; const bool notYetForce = qs.request (sayEarly) == ui::QuitWait::Step::Wait;
                    waitUntil ([&] { juce::String s3; qs.poll (s3); if (s3.isNotEmpty()) said = s3; return qs.forceOffered; }, 4000.0);
                    juce::String say3;
                    const bool force = qs.forceOffered && said.contains ("ISN'T RESPONDING") && said.contains ("STUCK FX") && qs.request (say3) == ui::QuitWait::Step::ForceNow;
                    sc->open = true;
                    bool sNow = false;
                    sNow = waitUntil ([&] { juce::String s4; return qs.poll (s4) == ui::QuitWait::Step::QuitNow; }, 3000.0);
                    waitDone();
                    const bool t5 = closedWhileStopping && clearedHidden && windowOk;
                    const bool t8 = keptOk && orderOk;
                    const bool t9 = qWaits && qNothing && sWaits && notYetForce && force && sNow && sc->alive == 0 && ui::RenderJob::live() == 0;
                    wl << " 5:" << (t5 ? "ok" : "NO") << "(window gone in " << juce::String ((int) closeMs) << " ms) 8:" << (t8 ? "ok" : "NO") << " 9:" << (t9 ? "ok" : "NO")
                       << "(" << (int) qWaits << (int) qNothing << (int) sWaits << (int) notYetForce << (int) force << (int) sNow << ")";
                    bp.testPluginFactory = nullptr;
                    tmp3.deleteRecursively(); tmp6.deleteRecursively();
                    ui::RenderJob::stuckAfter = stuckWas; ui::RenderJob::slowAfter = slowWas;
                    // (the planted control: the probe really stalls - with the gate shut its block hadn't returned while the checks above ran)
                    const bool planted = in2 && stillKept && plantedQuiet;
                    check (t1 && t2 && t3 && t4 && t5 && t6 && t7 && t8 && t9 && planted,
                           juce::String ("CP19 review s2 / s3: render lifecycle under fault injection (STUCK FX probe, released by the test) - 1 completes; 2 CANCEL while stuck says stopping, "
                                         "then names the plug-in, nothing made, song / undo / files kept, plug-in freed on the message thread after its thread left it; 3 late CANCEL removes "
                                         "only the folder it made; 4 slow plug-in completes, CANCEL stops within blocks; 5 closing while stopping, window closing at once; 6 every other render "
                                         "refused meanwhile; 7 RENDER THE RANGE reopened keeps its export; 8 kept job destroyed on the message thread before the processor; 9 quit waits, "
                                         "names a stuck plug-in, then quits at once only if asked again -") + wl);
                }
                check (aOk && aUndo && bOk, juce::String ("CP16 review s8: BOUNCE mode A - a new AS RECORDED instrument, no note changed (D4), one undo step ")
                       + (aOk ? "yes" : "NO") + ", undone " + (aUndo ? "yes" : "NO") + "; mode B - its EQ and DRIVE copied (a new effect id), no note changed " + (bOk ? "yes" : "NO"));
                check (cOk && cUndo, juce::String ("CP16 review s8: BOUNCE mode C (LOW used only here) - BOUNCE AND REPLACE, LOW is its raw bounce keeping its EQ, its notes one C-3 at line ")
                       + juce::String (place.line) + " track " + juce::String (place.track + 1) + " " + (cOk ? "yes" : "NO") + "; undone in one step " + (cUndo ? "yes" : "NO"));
                check (listsOutside && waits && nothingYet && cloneOk, juce::String ("CP16 review s8: BOUNCE mode C, LOW used elsewhere - the parts listed ") + (listsOutside ? "yes" : "NO")
                       + ", BOUNCE waits for CLONE AND REMAP or REPLACE EVERYWHERE (none chosen for you) " + (waits && nothingYet ? "yes" : "NO") + ", CLONE AND REMAP: a new instrument for this range only, LOW and block 1 untouched " + (cloneOk ? "yes" : "NO"));
                check (cancelOk && hiOk && gOk, juce::String ("CP16 review s8: BOUNCE - CANCEL while rendering makes nothing ") + (cancelOk ? "yes" : "NO")
                       + "; THE HIGHLIGHTED NOTES as before (ALL FX: a new instrument, the pattern unchanged) " + (hiOk ? "yes" : "NO") + "; A GROUP: its output as a new instrument, the pattern unchanged " + (gOk ? "yes" : "NO"));
            }
            auto& song = r.proc->song;
            auto key = [&] (int t, int g) { return mx.stripGroupKey (t, g); };
            // the sound: track 1 straight to the master, then through group 1 at unity - the same; group 1 at -6 dB heard (the control)
            auto renderOut = [&]   // (the song as the keys left it, played from the start by a fresh player: the same every time)
            {
                auto copy = std::make_unique<prv::Song> (song);
                auto pl = std::make_unique<prv::Player>(); pl->setSampleRate (48000); pl->setSong (copy.get()); pl->mixer().syncEffectsNow (copy->mixer); pl->playSong (0);
                std::vector<float> out, L (480), R (480);
                for (int i = 0; i < 100; ++i) { pl->render (L.data(), R.data(), 480); out.insert (out.end(), L.begin(), L.end()); out.insert (out.end(), R.begin(), R.end()); }
                return out;
            };
            const auto straight = renderOut();
            key (0, 0)->triggerClick(); settle(); pump (3);
            const bool toG1 = song.mixer.trackDest[0] == 1 && key (0, 0)->getToggleState() && r.proc->history.nextUndoLabel() == "TRACK 1 GOES TO GROUP 1";
            const auto viaGroup = renderOut();
            r.proc->withLock ([&] { song.mixer.group[0].volumeDb = -6.0f; });
            const auto quieter = renderOut();
            r.proc->withLock ([&] { song.mixer.group[0].volumeDb = 0.0f; });
            float dSame = 0, dCtl = 0, pk = 0;
            for (size_t i = 0; i < straight.size(); ++i) { dSame = std::max (dSame, std::abs (straight[i] - viaGroup[i])); dCtl = std::max (dCtl, std::abs (straight[i] - quieter[i])); pk = std::max (pk, std::abs (straight[i])); }
            // another replaces it (one lit); the lit one again: the master; the tooltip names the group
            key (0, 4)->triggerClick(); settle(); pump (3);
            int lit = 0; for (int g = 0; g < prv::kGroups; ++g) lit += key (0, g)->getToggleState();
            const bool replaced = song.mixer.trackDest[0] == 5 && lit == 1 && key (0, 4)->getToggleState();
            key (0, 4)->triggerClick(); settle(); pump (3);
            int litNone = 0; for (int g = 0; g < prv::kGroups; ++g) litNone += key (0, g)->getToggleState();
            const bool backToMaster = song.mixer.trackDest[0] == 0 && litNone == 0 && r.proc->history.nextUndoLabel() == "TRACK 1 GOES TO MASTER";
            const bool tip = key (1, 2)->getProperties()["prvTip"].toString().contains ("GROUP 3: PADS");
            // undo / redo, saved and read back
            key (1, 2)->triggerClick(); settle(); pump (2);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            const bool undone = song.mixer.trackDest[1] == 0 && ! key (1, 2)->getToggleState();
            r.proc->history.redo(); ed.refreshAll(); pump (2);
            const bool redone = song.mixer.trackDest[1] == 3 && key (1, 2)->getToggleState();
            const auto mb = prv::writeSong (song); auto back = std::make_unique<prv::Song>(); juce::String err;
            const bool saved = prv::readSong (mb.getData(), mb.getSize(), *back, err) && back->mixer.trackDest[1] == 3 && back->mixer.trackDest[0] == 0;
            // track 16, in ALL 16
            mx.setStripView (2); mx.resized(); pump (2);
            key (15, 7)->triggerClick(); pump (2);
            const bool sixteen = song.mixer.trackDest[15] == 8 && key (15, 7)->getToggleState();
            check (toG1 && dSame < 1e-5f && pk > 1e-3f && dCtl > 1e-3f && replaced && backToMaster && tip && undone && redone && saved && sixteen,
                   juce::String ("item 13: G1 sends track 1 to group 1 (one undo step) - the sound not doubled (unity group against the master path ")
                   + juce::String (dSame, 7) + ", the -6 dB control " + juce::String (dCtl, 4) + "); G5 replaces it (one lit); G5 again: the master; the tooltip names GROUP 3: PADS; "
                   "undone / redone; saved and read back; track 16's G8 in ALL 16 ("
                   + (toG1 ? "g1" : "G1 FAILED") + (replaced ? " replaced" : " NOT REPLACED") + (backToMaster ? " master" : " NOT BACK") + (tip ? " tip" : " NO TIP")
                   + (undone ? " undone" : " NOT UNDONE") + (redone ? " redone" : " NOT REDONE") + (saved ? " saved" : " NOT SAVED") + (sixteen ? " t16" : " T16 FAILED") + ")");
            snap (mx, ed, out, "pw15_item13_group_keys_polar.png");
        }
        // (owner testing corrections 22 Dec 2026, priority 2) the GROUPS view: the main mixer's own strips - 8 groups, SEND A, SEND B, the
        // master - the same sizes as the track strips; GROUPS beside DUCK, lit, again: back; each group's name, 8 inserts (its slots), sends
        // with PRE / POST, balance, G keys as its one destination (itself greyed, a loop greyed, the lit one again: the master), fader, meter,
        // MUTE, SOLO; one undo step each; no track-destination panel
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& mx = ed.mixer; auto& song = r.proc->song;
            r.proc->withLock ([&] { song.numTracks = 16; prv::mixroute::setTrackDest (song.mixer, 0, 1); });
            ed.setView (V::Mixer); ed.refreshAll(); pump (5);
            mx.setStripView (0); pump (2);
            const auto trackStrip = mx.stripAt (0)->getBounds(), trackFader = mx.stripFaderBounds (0);
            const bool besideDuck = mx.groupsBtn.getX() > mx.duckBtn.getRight() && mx.groupsBtn.getX() - mx.duckBtn.getRight() < 20
                                    && mx.lowEndBtn.getX() > mx.groupsBtn.getRight();
            mx.groupsBtn.triggerClick(); pump (3);
            const int g0 = prv::ui::MixerPage::kFirstGroupStrip;
            int shownGroups = 0, shownTracks = 0;
            for (int g = 0; g < prv::kGroups; ++g) shownGroups += mx.stripAt (g0 + g)->isVisible();
            for (int t = 0; t < 16; ++t) shownTracks += mx.stripAt (t)->isVisible();
            const bool retMaster = mx.stripAt (16)->isVisible() && mx.stripAt (17)->isVisible() && mx.stripAt (18)->isVisible();
            const auto gStrip = mx.stripAt (g0)->getBounds(), gFader = mx.stripFaderBounds (g0);
            const bool sameSize = gStrip == trackStrip && gFader == trackFader;
            const bool lit = mx.groupsBtn.getToggleState() && mx.groupsViewShown();
            bool order = true; for (int g = 1; g < prv::kGroups; ++g) order = order && mx.stripAt (g0 + g)->getX() > mx.stripAt (g0 + g - 1)->getX();
            order = order && mx.stripAt (16)->getX() > mx.stripAt (g0 + 7)->getX() && mx.stripAt (18)->getX() > mx.stripAt (17)->getX();
            snap (mx, ed, out, "pw15_groups_view_polar.png");
            // the G keys: itself greyed; G3 - group 1 goes to group 3; then group 3's G1 greyed (a loop); G3 again: the master
            auto key = [&] (int g, int k) { return mx.stripGroupKey (g0 + g, k); };
            const bool selfGrey = ! key (0, 0)->isEnabled() && key (0, 2)->isEnabled();
            key (0, 2)->triggerClick(); pump (2);
            const bool toG3 = song.mixer.group[0].dest == 3 && key (0, 2)->getToggleState() && r.proc->history.nextUndoLabel() == "GROUP 1 GOES TO GROUP 3";
            const bool loopGrey = ! key (2, 0)->isEnabled();
            const bool refused = ! mx.toggleGroupDest (2, 0) && song.mixer.group[2].dest == 0;
            key (0, 2)->triggerClick(); pump (2);
            const bool back = song.mixer.group[0].dest == 0 && ! key (0, 2)->getToggleState();
            // name, MUTE, SOLO, PRE, fader, balance, an insert's slot
            mx.renameGroupStrip (1, "bass");
            const bool named = song.mixer.group[1].name == "BASS" && r.proc->history.nextUndoLabel() == "GROUP 2 NAME";
            mx.refresh(); pump (2);
            const bool nameShown = mx.stripName (g0 + 1) == "BASS" && mx.stripName (g0 + 2) == "GROUP 3";
            mx.stripMuteKey (g0)->triggerClick(); pump (2);
            const bool muted = song.mixer.group[0].mute && mx.stripMuteKey (g0)->getToggleState();
            mx.stripMuteKey (g0)->triggerClick(); pump (2);
            const juce::String undoMute = r.proc->history.nextUndoLabel();
            const bool soloOk = [&] { r.proc->muteSolo.toggleGroupSolo (0, false); r.proc->applyMuteSolo(); const bool on = r.proc->muteSolo.groupSolo[0] && ! r.proc->player.mute[0].load() && r.proc->player.mute[1].load();
                                      r.proc->muteSolo.toggleGroupSolo (0, false); r.proc->applyMuteSolo(); return on; }();
            mx.groupSendPreToggle (0, 1);
            const bool pre = song.mixer.group[0].sendPre[1] && r.proc->history.nextUndoLabel() == "GROUP 1 SEND B PRE-FADER";
            mx.openEffect (prv::groupSlot (0, 0)); pump (3);
            const bool slotOk = mx.page() == prv::ui::MixerPage::Page::Effect && mx.effectSlot() == prv::groupSlot (0, 0);
            mx.showStrips(); pump (2);
            // the meter: track 1 into group 1, played - the group's meter is lit
            r.proc->withLock ([&] { r.proc->player.playSong (0, 0); });
            r.play (60);
            int64_t mc = 0;
            const bool meter = r.proc->heardMeters (mc).group[0] > 0.0f;   // (the strip's meter reads this shared, heard source - stages 10 / 11)
            r.proc->withLock ([&] { r.proc->player.stop(); });
            mx.groupsBtn.triggerClick(); pump (2);
            const bool backToTracks = ! mx.groupsViewShown() && mx.stripAt (0)->isVisible() && ! mx.stripAt (g0)->isVisible() && mx.stripView() == 0;
            check (besideDuck && shownGroups == 8 && shownTracks == 0 && retMaster && sameSize && lit && order && selfGrey && toG3 && loopGrey && refused && back && named
                   && muted && undoMute == "GROUP 1 UNMUTED" && soloOk && pre && slotOk && meter && backToTracks && nameShown,
                   juce::String ("owner testing P2: GROUPS (beside DUCK) shows 8 group strips, SEND A, SEND B and the master in that order - the track strip's own size and fader; "
                   "itself greyed, G3 routes group 1 (one undo step), a loop greyed and refused, G3 again: the master; rename, MUTE, SOLO, PRE, an insert's own slot, its meter; "
                   "GROUPS again: back to the tracks (") + juce::String (shownGroups) + " groups, " + juce::String (shownTracks) + " tracks"
                   + (sameSize ? ", same size" : ", SIZE " + gStrip.toString() + " vs " + trackStrip.toString()) + (selfGrey ? "" : ", SELF NOT GREY") + (toG3 ? "" : ", G3 FAILED")
                   + (loopGrey ? "" : ", LOOP NOT GREY") + (refused ? "" : ", LOOP ALLOWED") + (back ? "" : ", NOT BACK") + (named ? "" : ", NOT NAMED") + (muted ? "" : ", NOT MUTED")
                   + (soloOk ? "" : ", SOLO") + (pre ? "" : ", PRE") + (slotOk ? "" : ", SLOT") + (meter ? "" : ", METER") + (backToTracks ? "" : ", NOT BACK TO TRACKS") + ")");
        }
        // (item 12, owner testing corrections 22 Dec 2026, priority 4) a track's channel page under POLAR is its EQ only: no inserts, sends,
        // fader or AUTO knobs; the graph across the page; its point controls, SPECTRUM and < > kept; the AUTO knobs' CLEAR on the strip
        // name's right-click menu; every size
        for (auto [w, h] : { std::pair<int, int> { 1440, 940 }, std::pair<int, int> { 1280, 800 }, std::pair<int, int> { 2560, 1440 } })
        {
            Rig r (22, w, h);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            r.proc->withLock ([&] { r.proc->song.mixer.trackAuto[0][0] = prv::AutoTarget { prv::trackSlot (0, 0), 1, "TRACK 1 FILTER: RES" }; });
            ed.setView (V::Mixer); ed.refreshAll(); pump (3);
            mx.openChannel (0); pump (3);
            bool hidden = true;
            for (int k = 0; k < prv::kChannelInserts; ++k) hidden = hidden && ! mx.channelInsertKey (k).isVisible();
            hidden = hidden && ! mx.chSend[0].isVisible() && ! mx.chSend[1].isVisible() && ! mx.chPre[0].isVisible() && ! mx.chFader.isVisible()
                     && ! mx.chClearA.isVisible() && ! mx.chClearB.isVisible() && mx.chAutoBox.isEmpty() && mx.chInsertsBox.isEmpty();
            const bool kept = mx.eqGraph.isVisible() && mx.ptType.isVisible() && mx.eqSpecBtn.isVisible() && mx.eqFlatBtn.isVisible() && mx.ptFreq.isVisible()
                              && mx.prevBtn.isVisible() && mx.nextBtn.isVisible();
            const float wide = (float) mx.eqGraph.getWidth() / (float) mx.getWidth();
            mx.nextBtn.onClick(); pump (3);
            const bool nav = mx.channelTrack() == 1 && mx.trackEqOnly() && ! mx.channelInsertKey (0).isVisible();
            const juce::String sz = " (" + juce::String (w) + " x " + juce::String (h) + ")";
            if (w == 1440) snap (mx, ed, out, "pw15_item12_eq_only_polar.png");
            // the strip name's menu: CLEAR AUTO A, one undo step
            mx.showStrips(); pump (2);
            juce::StringArray asked; std::function<void (int)> answer;
            auto saved = prv::ui::menuHook();
            prv::ui::menuHook() = [&] (const juce::String&, const juce::StringArray& names, std::function<void (int)> f) { asked = names; answer = f; };
            mx.stripNameMenu (0);
            prv::ui::menuHook() = saved;
            int at = -1; for (int i = 0; i < asked.size(); ++i) if (asked[i].startsWith ("CLEAR AUTO A (V): TRACK 1 FILTER: RES")) at = i;
            if (at >= 0 && answer) { answer (at); pump (2); }
            const bool cleared = at >= 0 && ! r.proc->song.mixer.trackAuto[0][0].valid() && r.proc->history.nextUndoLabel() == "TRACK 1 AUTO A CLEARED";
            check (hidden && kept && wide > 0.95f && nav && cleared,
                   "item 12: a track's channel page (POLAR) is its EQ only - no inserts, sends, fader or AUTO knobs; the EQ " + juce::String (wide * 100.0f, 0)
                   + "% of the page wide, its point controls, SPECTRUM and < > kept (> to track 2: still the EQ only); CLEAR AUTO A on the strip name's menu, one undo step"
                   + sz + (hidden ? "" : " [SOMETHING ELSE SHOWN]") + (kept ? "" : " [A CONTROL MISSING]") + (nav ? "" : " [NAV]") + (cleared ? "" : " [MENU: " + asked.joinIntoString (" | ") + "]"));
        }
        // (item 33, owner testing corrections 22 Dec 2026, priority 5) the contextual workflow: open an effect, right-click a control, a new LFO
        // moves it; its tooltip names the modulator and where to edit it; the menu's EDIT goes to its tab here; one not on a tab (made on the
        // MODULATION page) - EDIT opens that page on it; all 32, links and lanes untouched. (M-5, owner 24 Dec 2026: this is the TB6 contextual
        // workflow, folded away by POLAR's V4 default - checked here in the earlier layout, kept in the code; the V4 right-click: TB14's M-5 checks)
        {
            const juce::ScopedValueSetter<bool> earlierLayout (prv::ui::modV4Default(), false);
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& mx = ed.mixer; auto& song = r.proc->song;
            const int slot = prv::trackSlot (0, 0);
            r.proc->withLock ([&] { prv::initFxSlot (song.mixer.slot (slot), prv::FxType::Filter); prv::fxid::ensure (song); });
            r.proc->updateMixerEffects();
            ed.setView (V::Mixer); ed.refreshAll(); pump (3);
            mx.openEffect (slot); pump (5);
            snapTo (ed, out, "pw15_item33_1_effect_before_polar.png");
            const int cutoff = 1;   // (FILTER: MODE, CUTOFF, RESO, MIX)
            auto menuOf = [&] (int param)
            {
                juce::StringArray names; std::vector<std::function<void()>> acts;
                for (auto& it : mx.modulationItems (slot, param)) { names.add (it.name); acts.push_back (it.action); }
                return std::make_pair (names, acts);
            };
            auto pick = [&] (int param, const juce::String& startsWith)
            {
                auto [names, acts] = menuOf (param);
                for (int i = 0; i < names.size(); ++i) if (names[i].startsWith (startsWith)) { acts[(size_t) i](); pump (3); mx.refresh(); pump (2); return true; }
                return false;
            };
            const auto first = menuOf (cutoff).first;
            const bool offered = first.contains ("A NEW LFO MOVES IT") && first.contains ("A NEW ENV MOVES IT");
            const bool made = pick (cutoff, "A NEW LFO MOVES IT");
            int m = -1; for (int k = 0; k < prv::kMods; ++k) for (const auto& rt : song.mixer.mods.mod[k].route) if (rt.valid() && rt.target == slot && rt.param == cutoff) m = k;
            const juce::String tip = mx.param[cutoff]->getProperties()["prvTip"].toString();
            const bool named = m >= 0 && tip.contains ("MOVED BY MOD " + juce::String (m + 1) + " (LFO, ITS LFO 1 TAB)");
            snapTo (ed, out, "pw15_item33_2_effect_lfo_assigned_polar.png");
            const auto second = menuOf (cutoff).first;
            const bool editHere = second.contains ("EDIT MOD " + juce::String (m + 1) + " (LFO) - ITS LFO 1 TAB HERE");
            mx.devMods->selectTab (prv::DeviceTab::Env1); pump (2);
            pick (cutoff, "EDIT MOD " + juce::String (m + 1));
            const bool onTab = mx.devMods->tab() == prv::DeviceTab::Lfo1;
            // its depth: the AMOUNT knob (half) - the knob shows the range it moves over and where it is now
            if (auto* amt = mx.devMods->knobNamed ("CUTOFF")) { amt->setValue (0.25f); if (amt->onChange) amt->onChange (0.25f); }
            pump (3); mx.refresh(); pump (2);
            const bool depth = [&] { for (const auto& rt : song.mixer.mods.mod[m].route) if (rt.valid() && rt.target == slot && rt.param == cutoff) return std::abs (rt.amount + 0.5f) < 0.02f; return false; }();
            snapTo (ed, out, "cp16_item33_3_depth_and_range_polar.png");
            // (CP15 review s9) a RANDOM made elsewhere (the MODULATION page) moving RESO: no tab shows it - MORE 1 does, and EDIT shows it in
            // the section (its own controls, its AMOUNT); the MODULATION page still has all 32 (MORE's last line)
            int rnd = song.mixer.mods.firstFree();
            r.proc->withLock ([&] { prv::initModulator (song.mixer.mods.mod[rnd], prv::ModSource::Random); prv::ModRoute q; q.target = slot; q.param = 2; q.amount = 0.3f; q.name = "TRACK 1 FILTER: RESO"; song.mixer.mods.mod[rnd].route[0] = q; });
            mx.refresh(); pump (2);
            const bool tipMore = mx.param[2]->getProperties()["prvTip"].toString().contains ("MOVED BY MOD " + juce::String (rnd + 1) + " (RANDOM, ITS MORE TAB)");
            const bool moreKey = mx.devMods->moreTabKey().isVisible() && mx.devMods->moreTabKey().getButtonText() == "MORE 1" && ! mx.devMods->moreTabKey().getToggleState();
            pick (2, "EDIT MOD " + juce::String (rnd + 1));
            const bool shownHere = mx.page() == prv::ui::MixerPage::Page::Effect && mx.devMods->shownOther() == rnd && mx.devMods->modulator() == rnd
                                   && mx.devMods->moreTabKey().getToggleState() && mx.devMods->knobNames().contains ("RESO");
            snapTo (ed, out, "cp16_item33_4_more_tab_random_in_section_polar.png");
            // a tab again: back to the tabs; MORE's last line: the MODULATION page on it
            mx.devMods->selectTab (prv::DeviceTab::Lfo1); pump (2);
            const bool backToTab = mx.devMods->shownOther() < 0 && mx.devMods->modulator() == m;
            bool page = false;
            for (auto& it : mx.devMods->moreMenuItems()) if (it.name.contains ("THE MODULATION PAGE")) { it.action(); pump (3); page = mx.page() == prv::ui::MixerPage::Page::Mods; }
            snapTo (ed, out, "pw15_item33_3_modulation_page_overview_polar.png");
            check (offered && made && named && editHere && onTab && depth && tipMore && moreKey && shownHere && backToTab && page,
                   "item 33 (priority 5; CP15 review s9): right-click CUTOFF - A NEW LFO MOVES IT; its tooltip says MOVED BY MOD " + juce::String (m + 1) + " (LFO, ITS LFO 1 TAB); the menu's EDIT goes to that tab here; "
                   "its depth on the AMOUNT knob; a RANDOM made on the MODULATION page: the tooltip says ITS MORE TAB, MORE 1 shows it in the section (EDIT), a tab goes back, the MODULATION page from MORE ("
                   + juce::String (offered ? "offered" : "NOT OFFERED") + (made ? " made" : " NOT MADE")
                   + (named ? " named" : " TIP: " + tip.replaceCharacter ('\n', '|')) + (editHere ? " edit-here" : " NO EDIT: " + second.joinIntoString (" / ")) + (onTab ? " tab" : " NOT ON TAB")
                   + (depth ? " depth" : " NO DEPTH") + (tipMore ? " tip-more" : " NO MORE TIP: " + mx.param[2]->getProperties()["prvTip"].toString().replaceCharacter ('\n', '|'))
                   + (moreKey ? " more-key" : " NO MORE KEY ('" + mx.devMods->moreTabKey().getButtonText() + "')") + (shownHere ? " shown" : " NOT SHOWN") + (backToTab ? " back" : " NOT BACK")
                   + (page ? " page" : " NOT THE PAGE") + ")");
        }
        // (CP15 review s3 / s4 / s5 / s7 / s8) every strip's EQ key opens its EQ page - a group's, a return's, the master's - EQ only (no inserts,
        // sends, fader or AUTO knobs), the hover readout, < > round its own kind, an undo step named for it, saved; a return's G1-G8 under
        // its PAN: into one group (its only output), the lit one again: the master, a group sending back to it greyed and refused; a group's
        // send that would close a circle not raised (with the reason); at 1440 x 940, 1280 x 800, 2056 x 1224 and 2560 x 1440
        for (auto [w, h] : { std::pair<int, int> { 1440, 940 }, std::pair<int, int> { 1280, 800 }, std::pair<int, int> { 2056, 1224 }, std::pair<int, int> { 2560, 1440 } })
        {
            Rig r (22, w, h);
            auto& ed = *r.ed; auto& mx = ed.mixer; auto& song = r.proc->song;
            const juce::String sz = " (" + juce::String (w) + " x " + juce::String (h) + ")";
            r.proc->withLock ([&] { song.numTracks = 16; song.mixer.group[0].name = "DRUMS"; prv::mixroute::setTrackDest (song.mixer, 0, 1); song.mixer.group[2].send[0] = 0.5f; });
            ed.setView (V::Mixer); ed.refreshAll(); pump (5);
            const int g0 = prv::ui::MixerPage::kFirstGroupStrip;
            // the EQ pages: group 1 (from the GROUPS view), return B, the master
            mx.showGroupsView (true); pump (3);
            auto eqKeyOf = [&] (int strip) -> juce::Button* { for (auto* c : mx.stripAt (strip)->getChildren()) if (auto* b = dynamic_cast<juce::Button*> (c)) if (b->getButtonText().startsWith ("EQ") && b->isVisible()) return b; return nullptr; };
            bool pagesOk = true; juce::String why;
            struct Want { int strip; int ch; const char* name; };
            for (const auto& wnt : { Want { g0, prv::kEqChannelGroup0, "GROUP 1: DRUMS" }, Want { 17, prv::kEqChannelReturn0 + 1, "SEND B RETURN" }, Want { 18, prv::kEqChannelMaster, "MASTER" } })
            {
                mx.showStrips(); if (wnt.strip >= g0) mx.showGroupsView (true); pump (2);
                auto* k = eqKeyOf (wnt.strip);
                if (k == nullptr) { pagesOk = false; why << " no EQ key on strip " << wnt.strip; continue; }
                k->triggerClick(); pump (3);
                bool hidden = mx.trackEqOnly() && mx.eqGraph.isVisible() && mx.eqChannel() == wnt.ch;
                for (int i = 0; i < 8; ++i) hidden = hidden && ! mx.channelInsertKey (i).isVisible();
                hidden = hidden && mx.pageTitle().contains (wnt.name) && (float) mx.eqGraph.getWidth() > mx.getWidth() * 0.9f;
                const int before = song.mixer.eqOfChannel (wnt.ch).points();
                mx.eqGraph.addPointAt (mx.eqGraph.getLocalBounds().getCentre().toFloat().translated (0.0f, -20.0f)); pump (2);
                const bool added = song.mixer.eqOfChannel (wnt.ch).points() == before + 1 && r.proc->history.nextUndoLabel() == juce::String (wnt.name) + " EQ ADD POINT";
                if (! hidden || ! added) { pagesOk = false; why << " " << wnt.name << ": " << (hidden ? "" : "NOT EQ-ONLY (title '" + mx.pageTitle() + "') ") << (added ? "" : "no point / undo '" + r.proc->history.nextUndoLabel() + "'"); }
                if (wnt.strip == g0 && w == 1440) snapTo (ed, out, "cp16_group_eq_page_polar.png");
            }
            // < > round the groups (8 then back to 1)
            mx.openChannel (prv::kEqChannelGroup0 + 7); pump (2);
            mx.nextBtn.triggerClick(); pump (2);
            const bool round = mx.eqChannel() == prv::kEqChannelGroup0;
            mx.prevBtn.triggerClick(); pump (2);
            const bool roundBack = mx.eqChannel() == prv::kEqChannelGroup0 + 7;
            // undo the master's point: gone
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            const bool undone = song.mixer.master.eq.points() == 0;
            // a return's G keys: under its PAN; G2 - return A into group 2; G3 greyed (group 3 sends to A) and refused; the lit one: the master
            mx.showStrips(); mx.setStripView (0); pump (3);
            const auto rp = mx.stripPanBounds (16), rf = mx.stripFaderBounds (16);
            bool placed = true;
            for (int g = 0; g < prv::kGroups; ++g)
            {
                auto* k = mx.stripGroupKey (16, g);
                placed = placed && k != nullptr && k->isVisible() && k->getY() >= rp.getBottom() && k->getBottom() <= rf.getY();
            }
            mx.stripGroupKey (16, 1)->triggerClick(); pump (2);
            const bool intoG2 = song.mixer.ret[0].dest == 2 && mx.stripGroupKey (16, 1)->getToggleState() && r.proc->history.nextUndoLabel() == "SEND A'S RETURN GOES TO GROUP 2";
            const juce::String tipG2 = mx.stripGroupKey (16, 1)->getProperties()["prvTip"].toString();
            const bool g3Grey = ! mx.stripGroupKey (16, 2)->isEnabled() && mx.stripGroupKey (16, 2)->getProperties()["prvTip"].toString().contains ("a loop");
            const bool g3Refused = ! mx.toggleReturnDest (0, 2) && song.mixer.ret[0].dest == 2;
            if (w == 1440) snapTo (ed, out, "cp16_return_group_keys_polar.png");
            // group 2's send A can't be raised now (A goes into group 2): not raised, with the reason
            mx.showGroupsView (true); pump (2);
            juce::String said; auto keepSt = mx.onStatus; mx.onStatus = [&said] (const juce::String& m) { said = m; };
            if (auto* sb = mx.stripSendBar (g0 + 1, 0)) if (sb->onChange) sb->onChange (0.6f);
            mx.onStatus = keepSt;
            const bool sendRefused = song.mixer.group[1].send[0] == 0.0f && said.contains ("LOOP");
            // saved and read back
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("cp16_bus_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)) + ".prv");
            ed.writeSongTo (f, false); ed.waitForSave(); ed.finishSaving();
            auto back = std::make_unique<prv::Song>(); juce::String err; juce::StringArray notes;
            const bool saved = prv::loadSongFile (f, *back, err, notes) && back->mixer.ret[0].dest == 2 && back->mixer.group[0].eq.points() == 1 && back->mixer.ret[1].eq.points() == 1;
            f.deleteFile();
            mx.stripGroupKey (16, 1)->triggerClick(); pump (2);
            const bool backToMaster = song.mixer.ret[0].dest == 0 && r.proc->history.nextUndoLabel() == "SEND A'S RETURN GOES TO MASTER";
            check (pagesOk && round && roundBack && undone && placed && intoG2 && tipG2.containsIgnoreCase ("only output") && g3Grey && g3Refused && sendRefused && saved && backToMaster,
                   "CP15 review: a group's, a return's and the master's EQ key opens its EQ-only page (a point added, named undo, < > round the groups, undone); a return's G keys under PAN "
                   "(into group 2, a sending group greyed and refused, back to the master); a looping group send not raised; saved" + sz
                   + (pagesOk ? "" : " -" + why) + (round && roundBack ? "" : " NOT ROUND") + (undone ? "" : " NOT UNDONE") + (placed ? "" : " KEYS NOT UNDER PAN")
                   + (intoG2 ? "" : " NOT INTO G2 ('" + r.proc->history.nextUndoLabel() + "')") + (g3Grey && g3Refused ? "" : " G3 NOT REFUSED") + (sendRefused ? "" : " SEND RAISED ('" + said + "')")
                   + (saved ? "" : " NOT SAVED (" + err + ")") + (backToMaster ? "" : " NOT BACK"));
        }
        // (item 40, CP15 review s8) one EQ on every EQ page - an instrument's, a track's, a group's, a return's, the master's: BYPASS (heard flat,
        // its points kept), A / B (which set is heard), COPY A TO B, RESET, named PRESETS saved on one page and loaded on another; one undo step
        // each, named for whose EQ; saved and read back
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& mx = ed.mixer; auto& song = r.proc->song;
            const juce::String keepPresets = prv::prefs().getValue ("eqPresets");
            prv::prefs().setValue ("eqPresets", "");
            r.proc->withLock ([&] { song.numTracks = 8; });
            ed.setView (V::Mixer); ed.refreshAll(); pump (5);
            auto runMenu = [&] (std::vector<prv::ui::MenuItem> items, const juce::String& start) { for (auto& it : items) if (it.name.startsWith (start)) { it.action(); pump (2); return true; } return false; };
            bool allOk = true; juce::String why;
            struct Page { std::function<void()> open; std::function<prv::ChannelEq&()> eq; juce::String owner; };
            std::vector<Page> pages = {
                { [&] { mx.openInstrumentEq (0); }, [&]() -> prv::ChannelEq& { return song.instruments[0].eq; }, "" },
                { [&] { mx.openChannel (2); }, [&]() -> prv::ChannelEq& { return song.mixer.ch[2].eq; }, "TRACK 3 " },
                { [&] { mx.openChannel (prv::kEqChannelGroup0 + 1); }, [&]() -> prv::ChannelEq& { return song.mixer.group[1].eq; }, "GROUP 2 " },
                { [&] { mx.openChannel (prv::kEqChannelReturn0); }, [&]() -> prv::ChannelEq& { return song.mixer.ret[0].eq; }, "SEND A RETURN " },
                { [&] { mx.openChannel (prv::kEqChannelMaster); }, [&]() -> prv::ChannelEq& { return song.mixer.master.eq; }, "MASTER " } };
            for (auto& pg : pages)
            {
                pg.open(); pump (3);
                const bool keys = mx.eqBypassBtn.isVisible() && mx.eqABtn.isVisible() && mx.eqBBtn.isVisible() && mx.eqABMenuBtn.isVisible() && mx.eqPresetBtn.isVisible()
                                  && mx.eqABtn.getToggleState() && ! mx.eqBBtn.getToggleState() && mx.getLocalBounds().contains (mx.eqPresetBtn.getBounds());
                mx.eqGraph.addPointAt (mx.eqGraph.getLocalBounds().getCentre().toFloat().translated (-60.0f, -40.0f)); pump (2);
                const prv::ChannelEq withA = pg.eq();
                mx.eqBypassBtn.setToggleState (true, juce::dontSendNotification); mx.eqBypassBtn.onClick(); pump (2);
                const bool byp = pg.eq().bypass && ! pg.eq().heard() && pg.eq().points() == 1 && r.proc->history.nextUndoLabel() == pg.owner + "EQ BYPASS ON";
                mx.eqBypassBtn.setToggleState (false, juce::dontSendNotification); mx.eqBypassBtn.onClick(); pump (2);
                mx.eqBBtn.triggerClick(); pump (2);
                const bool onB = pg.eq().onB && pg.eq().points() == 0 && mx.eqBBtn.getToggleState() && r.proc->history.nextUndoLabel() == pg.owner + "EQ B";
                mx.eqABtn.triggerClick(); pump (2);
                const bool backA = ! pg.eq().onB && pg.eq().band[0] == withA.band[0] && pg.eq().points() == 1;
                const bool copied = runMenu (mx.eqABMenuItems(), "COPY A TO B") && pg.eq().altUsed() && pg.eq().alt[0] == pg.eq().band[0];
                if (! (keys && byp && onB && backA && copied)) { allOk = false; why << " [" << (pg.owner.isEmpty() ? juce::String ("INSTRUMENT 01") : pg.owner.trim()) << ": keys " << (int) keys << " bypass " << (int) byp
                                                                                    << " B " << (int) onB << " back " << (int) backA << " copy " << (int) copied << " undo '" << r.proc->history.nextUndoLabel() << "']"; }
            }
            // a preset saved on track 3's page, loaded on the master's (reset first), deleted
            mx.openChannel (2); pump (2);
            mx.saveEqPreset ("warm cut");
            mx.openChannel (prv::kEqChannelMaster); pump (2);
            runMenu (mx.eqABMenuItems(), "RESET A AND B");
            const bool reset = song.mixer.master.eq.isDefault();
            const bool listed = [&] { for (auto& it : mx.eqPresetMenuItems()) if (it.name == "LOAD WARM CUT") return true; return false; }();
            runMenu (mx.eqPresetMenuItems(), "LOAD WARM CUT");
            const bool loaded = song.mixer.master.eq.band[0] == song.mixer.ch[2].eq.band[0] && r.proc->history.nextUndoLabel() == "MASTER EQ PRESET WARM CUT";
            snapTo (ed, out, "cp16_item40_master_eq_ab_presets_polar.png");
            runMenu (mx.eqPresetMenuItems(), "DELETE WARM CUT");
            const bool deleted = [&] { for (auto& it : mx.eqPresetMenuItems()) if (it.name.contains ("WARM CUT")) return false; return true; }();
            // saved: track 3 with B heard, the group bypassed
            r.proc->withLock ([&] { song.mixer.ch[2].eq.selectAB (true); song.mixer.group[1].eq.bypass = true; });
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("cp16_eqab_" + juce::String (juce::Random::getSystemRandom().nextInt (1 << 30)) + ".prv");
            ed.writeSongTo (f, false); ed.waitForSave(); ed.finishSaving();
            auto back = std::make_unique<prv::Song>(); juce::String err; juce::StringArray notes;
            const bool saved = prv::loadSongFile (f, *back, err, notes) && back->mixer.ch[2].eq == song.mixer.ch[2].eq && back->mixer.group[1].eq.bypass && back->instruments[0].eq == song.instruments[0].eq;
            f.deleteFile();
            prv::prefs().setValue ("eqPresets", keepPresets); prv::prefs().saveIfNeeded();
            check (allOk && reset && listed && loaded && deleted && saved,
                   "item 40: BYPASS, A / B, COPY A TO B on the instrument's, a track's, a group's, a return's and the master's EQ pages (named undo steps); RESET; a preset saved on track 3, "
                   "loaded on the master, deleted; B heard and BYPASS saved and read back" + why + (reset ? "" : " NOT RESET") + (listed && loaded ? "" : " PRESET NOT LOADED ('" + r.proc->history.nextUndoLabel() + "')")
                   + (deleted ? "" : " NOT DELETED") + (saved ? "" : " NOT SAVED (" + err + ")"));
        }
        // (item 39, CP15 review s10) the strips' metering point: METER cycles POST (what is heard) > PRE (before the fader) > INPUT (before EQ
        // and inserts) - lit and named while not POST; the player measures the points only then; each strip's meter shows its point (a
        // track's, a group's, a return's); the master the output; the overload mark kept; at 1440 x 940 and 1280 x 800
        for (auto [w, h] : { std::pair<int, int> { 1440, 940 }, std::pair<int, int> { 1280, 800 } })
        {
            Rig r (22, w, h);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            ed.setView (V::Mixer); ed.refreshAll(); pump (5);
            const bool inHeader = mx.meterBtn.isVisible() && mx.getLocalBounds().contains (mx.meterBtn.getBounds()) && mx.meterBtn.getButtonText() == "METER: POST" && ! mx.meterBtn.getToggleState()
                                  && ! r.proc->player.meterPointsWanted.load();
            prv::Player::Meters hm; hm.valid = true;
            hm.track[0] = 0.1f; hm.trackPre[0] = 0.2f; hm.trackIn[0] = 0.4f;
            hm.ret[0] = 0.11f; hm.retPre[0] = 0.22f; hm.retIn[0] = 0.44f; hm.outL = hm.outR = 0.33f;
            bool rightSource = true; juce::String seen;
            const float want[3][3] = { { 0.1f, 0.11f, 0.33f }, { 0.2f, 0.22f, 0.33f }, { 0.4f, 0.44f, 0.33f } };
            for (int pt = 0; pt < 3; ++pt)
            {
                if (pt > 0) { mx.meterBtn.triggerClick(); pump (2); }
                for (int strip : { 0, 16, 18 }) mx.tickStripsWith (hm);
                const float a = mx.stripMeterLevel (0), b = mx.stripMeterLevel (16), c = mx.stripMeterLevel (18);
                seen << " [" << pt << ": " << a << " " << b << " " << c << "]";
                rightSource = rightSource && std::abs (a - want[pt][0]) < 1e-6f && std::abs (b - want[pt][1]) < 1e-6f && std::abs (c - want[pt][2]) < 1e-6f;
                if (pt == 1 && w == 1440) snapTo (ed, out, "cp16_item39_meter_pre_fader_polar.png");
            }
            const bool namedInput = mx.meterBtn.getButtonText() == "METER: INPUT" && mx.meterBtn.getToggleState() && r.proc->player.meterPointsWanted.load();
            mx.meterBtn.triggerClick(); pump (2);
            const bool backPost = mx.meterPoint() == 0 && ! r.proc->player.meterPointsWanted.load() && mx.meterBtn.getButtonText() == "METER: POST";
            // the group strips too (GROUPS view): PRE shows a group's pre-fader level
            prv::Player::Meters g = hm; g.group[0] = 0.05f; g.groupPre[0] = 0.15f; g.groupIn[0] = 0.25f;
            mx.showGroupsView (true); pump (2);
            mx.setMeterPoint (1); mx.tickStripsWith (g);
            const bool groupPre = std::abs (mx.stripMeterLevel (prv::ui::MixerPage::kFirstGroupStrip) - 0.15f) < 1e-6f;
            mx.setMeterPoint (2); mx.tickStripsWith (g);
            const bool groupIn = std::abs (mx.stripMeterLevel (prv::ui::MixerPage::kFirstGroupStrip) - 0.25f) < 1e-6f;
            mx.setMeterPoint (0); mx.showGroupsView (false); pump (2);
            check (inHeader && rightSource && namedInput && backPost && groupPre && groupIn,
                   "item 39: METER in the mixer's header cycles POST > PRE > INPUT > POST (lit and named, measured only then); a track's, a return's and a group's meter shows that point, "
                   "the master the output (" + juce::String (w) + " x " + juce::String (h) + ")" + (inHeader ? "" : " NOT IN THE HEADER") + (rightSource ? "" : " SOURCES" + seen)
                   + (namedInput ? "" : " NOT NAMED") + (backPost ? "" : " NOT BACK") + (groupPre && groupIn ? "" : " GROUP NOT"));
        }
        // (NEW-062 Option B, CP13 review priority 2) AUTOMATION LANE TIMING: a song from before with lanes is legacy - right-click SONG says so;
        // CORRECT asks first, then one undo step; the DIAGNOSTIC page shows the mode; back to legacy the same way
        {
            Rig r (22, 1440, 940);
            auto& ed = *r.ed;
            r.proc->withLock ([&]
            {
                auto& sg = r.proc->song;
                prv::initFxSlot (sg.mixer.slot (prv::trackSlot (0, 0)), prv::FxType::Filter);
                prv::AutoLane ln; ln.target = prv::trackSlot (0, 0); ln.param = 0; ln.name = "TRACK 1 FILTER: CUTOFF";
                ln.points = { prv::AutoPoint { 0.0f, 0.1f, 0.0f }, prv::AutoPoint { 16.0f, 0.9f, 0.0f } };
                sg.blocks[0].lanes = { ln };
                prv::fxid::ensure (sg);
                sg.automationLegacy = true;   // (as a song from before opens)
            });
            r.proc->updateMixerEffects();
            ed.refreshAll(); pump (3);
            auto& cb = ed.getChoice();
            auto findAnswer = [&] (const juce::String& what) { for (int i = 0; i < cb.numAnswers(); ++i) if (cb.answerText (i).contains (what)) return i; return -1; };
            ed.playSongBtn.onRightClick(); pump (3);
            const int item = findAnswer ("AUTOMATION LANES: LEGACY TIMING");
            const bool shownLegacy = cb.isShowing() && item >= 0 && cb.answerText (item).contains ("CORRECT IT");
            snapTo (ed, out, "pw_new062_song_menu_legacy_polar.png");
            if (item >= 0) cb.choose (item);
            pump (5);
            const bool asks = cb.isShowing() && cb.getTitle().contains ("A TICK EARLY") && cb.answerText (0).startsWith ("CORRECT");
            snapTo (ed, out, "pw_new062_correct_asks_polar.png");
            if (asks) cb.choose (0);
            pump (3);
            const bool corrected = ! r.proc->song.automationLegacy && ed.statusText.contains ("CORRECTED") && r.proc->history.nextUndoLabel() == "AUTOMATION TIMING: CORRECTED";
            ed.openTiming(); pump (3);
            bool rowCorrected = false;
            for (const auto& l : ed.getTiming().shownLines()) if (l.label == "AUTOMATION LANE TIMING" && l.value.startsWith ("CORRECTED")) rowCorrected = true;
            snapTo (ed, out, "pw_new062_diagnostic_corrected_polar.png");
            ed.getTiming().close(); pump (2);
            r.proc->history.undo(); ed.refreshAll(); pump (2);
            const bool undone = r.proc->song.automationLegacy;
            r.proc->history.redo(); ed.refreshAll(); pump (2);
            const bool redone = ! r.proc->song.automationLegacy;
            // back to legacy: offered and asked the same way
            ed.playSongBtn.onRightClick(); pump (3);
            const int back = findAnswer ("AUTOMATION LANES: CORRECTED TIMING");
            if (back >= 0) cb.choose (back);
            pump (5);
            const bool backAsks = cb.isShowing() && cb.answerText (0).startsWith ("BACK TO LEGACY");
            if (backAsks) cb.choose (0);
            pump (3);
            const bool backLegacy = r.proc->song.automationLegacy;
            // KEEP changes nothing
            ed.playSongBtn.onRightClick(); pump (3);
            if (const int again = findAnswer ("AUTOMATION LANES:"); again >= 0) cb.choose (again);
            pump (5);
            if (cb.isShowing()) cb.choose (1);
            pump (3);
            const bool keptLegacy = r.proc->song.automationLegacy;
            check (shownLegacy && asks && corrected && rowCorrected && undone && redone && backAsks && backLegacy && keptLegacy,
                   juce::String ("NEW-062: right-click SONG shows the song's AUTOMATION LANES timing (legacy, as saved); CORRECT asks first, then one undo step "
                   "'AUTOMATION TIMING: CORRECTED' (undone, redone); the DIAGNOSTIC page shows it; back to legacy asked the same way; KEEP changes nothing (")
                   + (shownLegacy ? "menu" : "NO MENU ITEM") + (asks ? " asks" : " DIDN'T ASK") + (corrected ? " corrected" : " NOT CORRECTED") + (rowCorrected ? " row" : " NO ROW")
                   + (undone ? " undone" : " NOT UNDONE") + (redone ? " redone" : " NOT REDONE") + (backLegacy ? " back" : " NOT BACK") + (keptLegacy ? " kept" : " CHANGED") + ")");
        }
        // (D8, item 33) modulators moving modulators, from a knob's right-click: offered only by a modulator it doesn't move (no circles),
        // the M mark when linked, one undo step, undone and redone. (M-5: the TB6 section's workflow - the earlier layout; under the V4 default
        // the same section opens from SONG MODULATORS' ALL SETTINGS, checked in TB14's M-5 part)
        {
            const juce::ScopedValueSetter<bool> earlierLayout (prv::ui::modV4Default(), false);
            Rig r (22, 1440, 940);
            auto& ed = *r.ed; auto& mx = ed.mixer;
            auto& dp = mx.deviceModPanel();
            const int slot = prv::trackSlot (0, 0);
            r.proc->withLock ([&]
            {
                auto& sg = r.proc->song;
                prv::initFxSlot (sg.mixer.slot (slot), prv::FxType::Filter);
                auto& mods = sg.mixer.mods;
                mods.mod[0].source = prv::ModSource::Lfo; mods.mod[0].p[1] = 0.4f;
                { prv::ModRoute q; q.target = slot; q.param = 0; q.amount = 0.5f; q.name = "TRACK 1 FILTER: CUTOFF"; mods.mod[0].route[0] = q; }
                mods.mod[1].source = prv::ModSource::Macro; mods.mod[1].p[0] = 0.5f;
                mods.mod[3].source = prv::ModSource::Lfo;                                   // (moved by mod 1's LFO: can't move it back)
                { prv::ModRoute q; q.target = prv::kModModBase + 3; q.param = 1; q.amount = 0.3f; q.name = "MOD 4: RATE"; mods.mod[0].route[1] = q; }
                mods.mod[4].source = prv::ModSource::Env;
            });
            r.proc->updateMixerEffects();
            ed.setView (V::Mixer); pump (2);
            mx.openEffect (slot); pump (3);
            dp.selectTab (prv::DeviceTab::Lfo1); pump (3);
            dp.menuQuiet = true;
            const auto items = dp.knobMenuItems ("RATE");
            const bool offers = items.contains ("MOD 2 (MACRO) MOVES IT") && items.contains ("MOD 5 (ENV) MOVES IT");
            bool noCircle = true;
            for (const auto& it : items) noCircle = noCircle && ! it.startsWith ("MOD 4 ");
            check (dp.knobModParam ("RATE") == 1 && offers && noCircle,
                   "POLAR: D8: right-click on an LFO's RATE offers the modulators that may move it (MOD 2, MOD 5) and not one it moves (MOD 4: a circle) - " + items.joinIntoString (" / "));
            snapTo (ed, out, "pw_d8_before_link.png");
            const int stepsBefore = r.proc->history.undoCount();
            const bool linked = dp.linkFrom (1, 1);
            ed.refreshAll(); pump (3);
            const auto& rt = r.proc->song.mixer.mods.mod[1].route[0];
            check (linked && rt.target == prv::kModModBase + 0 && rt.param == 1 && dp.knobLinked ("RATE") && r.proc->history.undoCount() == stepsBefore + 1,
                   "POLAR: D8: MOD 2 now moves MOD 1's RATE - one undo step, the RATE knob marked M");
            check (! dp.linkFrom (3, 1), "POLAR: D8: a link that would close a circle (MOD 4 moving MOD 1, which moves it) is refused");
            snapTo (ed, out, "pw_d8_link_marked.png");
            r.proc->history.undo(); ed.refreshAll(); pump (3);
            const bool undone = ! r.proc->song.mixer.mods.mod[1].route[0].valid() && ! dp.knobLinked ("RATE");
            r.proc->history.redo(); ed.refreshAll(); pump (3);
            const bool redone = r.proc->song.mixer.mods.mod[1].route[0].target == prv::kModModBase + 0 && dp.knobLinked ("RATE");
            check (undone && redone, "POLAR: D8: the link undone (gone, no M) and redone (back, M)");
            const auto after = dp.knobMenuItems ("RATE");
            check (after.contains ("MOD 2 STOPS MOVING IT"), "POLAR: D8: the right-click then offers MOD 2 STOPS MOVING IT");
            dp.unlinkFrom (1, 1); ed.refreshAll(); pump (2);
            check (! r.proc->song.mixer.mods.mod[1].route[0].valid() && ! dp.knobLinked ("RATE"), "POLAR: D8: STOPS MOVING IT removes the link");
            // (item 33) an effect knob's right-click: a modulation source - a new one on this effect, or one already in the song
            auto names = [&] (int param) { juce::StringArray a; for (const auto& it : mx.modulationItems (slot, param)) a.add (it.name); return a; };
            const auto res = names (1);   // (the FILTER's CUTOFF: nothing moves it yet)
            const bool srcOffered = res.contains ("A NEW LFO MOVES IT") && res.contains ("A NEW ENV MOVES IT") && res.contains ("A NEW STEPPER MOVES IT")
                                    && res.contains ("MOD 2 (MACRO) MOVES IT TOO") && res.contains ("MOD 1 (LFO) MOVES IT TOO");
            check (srcOffered, "POLAR: D8 item 33: an effect knob's right-click offers modulation sources (a new LFO / ENV / STEPPER, the song's modulators) - " + res.joinIntoString (" / "));
            for (const auto& it : mx.modulationItems (slot, 1)) if (it.name == "MOD 2 (MACRO) MOVES IT TOO") it.action();
            ed.refreshAll(); pump (2);
            bool moved = false;
            for (const auto& q : r.proc->song.mixer.mods.mod[1].route) moved = moved || (q.valid() && q.target == slot && q.param == 1);
            const auto res2 = names (1);
            check (moved && res2.contains ("MOD 2 (MACRO) STOPS MOVING IT"), "POLAR: D8 item 33: MOD 2 now moves the CUTOFF, and the menu offers STOPS MOVING IT");
            const int modsBefore = r.proc->song.mixer.mods.used();
            for (const auto& it : mx.modulationItems (slot, 2)) if (it.name == "A NEW ENV MOVES IT") it.action();
            ed.refreshAll(); pump (3);
            const int envMod = prv::deviceModulator (r.proc->song.mixer.mods, slot, prv::DeviceTab::Env1);
            check (r.proc->song.mixer.mods.used() == modsBefore + 1 && envMod >= 0 && r.proc->song.mixer.mods.mod[envMod].route[0].param == 2,
                   "POLAR: D8 item 33: A NEW ENV MOVES IT - a new ENV on the effect's ENV 1 tab moving its RESO");
        }
    }

    static void macFeedback (const juce::File& out)
    {
        macPlayKeys (out);
        macMorphShape (out);
        macAll16 (out);
        macLiveMod (out);
        macSpectrum (out);
        macParams (out);
        macSeqAll16 (out);
        mf007Spectra (out);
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
            const auto heldBefore = prv::Diagnostics::get().holders();   // (TB6 WP15 diagnostic: the holds during this paint run)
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
            {
                // (TB6 WP15, the WORKBENCH timing finding: CP3 s4, failed once at 4.043 ms with both cores compiling) what held
                // the lock past 0.5 ms while it painted (file:line, times, longest) and how many waits: a diagnostic, not a check -
                // a long wait with no long hold is the waiter preempted, a long hold is the holder (preempted or slow)
                juce::String held;
                for (const auto& h : prv::Diagnostics::get().holders())
                {
                    int64_t n0 = 0; double t0 = 0;
                    for (const auto& b0 : heldBefore) if (b0.file == h.file && b0.line == h.line) { n0 = b0.count; t0 = b0.totalMs; }
                    if (h.count > n0) held << " " << juce::File (h.file).getFileName() << ":" << h.line << " " << (int) (h.count - n0) << "x " << juce::String ((h.totalMs - t0) / (double) (h.count - n0), 3) << " ms on average;";
                }
                line ("        lock waits " + juce::String ((int) c.lockWaits) + "; holds past 0.5 ms:" + (held.isEmpty() ? juce::String (" none") : held));
            }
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
    // (Test Build 3, NEW-031) every line reaches the log at once: on Windows the run stopped early and its buffered output
    // was cut off mid-line, so the last check before the stop could not be seen. Unbuffered, the log ends at the last line
    // actually reached
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    // (NEW-031, after the Test Build 3 review) an abnormal end says so in this log: the exception or signal, where in the run, and
    // on Windows the stack; and each section starts with a line of the process's memory and handles. Test tool only
    prv_test::installRunGuard ("ui2_test");
    if (const char* plant = std::getenv ("UI2_PLANT_END"))
    {
        // the run guard's planted control: UI2_PLANT_END=access | abort | terminate ends the program on purpose here, so a run
        // can show that each kind of end is reported. Never set by the workflow's real run
        prv_test::runGuardSection ("planted control");
        const juce::String kind (plant);
        if (kind == "access") { volatile int* volatile p = nullptr; *p = 1; }
        if (kind == "abort") std::abort();
        if (kind == "terminate") std::terminate();
        return 2;
    }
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
    line ("TWISTED TRACKER (PAULA'S REVENGE) - UI-2 ACCEPTANCE TESTS (tools/gui_audit/ui2_test.cpp)");
    if (const char* only = std::getenv ("UI2_ONLY"))
    {
        // (development) one section on its own: UI2_ONLY=editorReproduction. Never set by the workflow's run
        const juce::String s (only);
        prv_test::runGuardSection (only);
        if (s == "editorReproduction") Ui2Test::editorReproduction();
        if (s == "modCapacity") Ui2Test::modCapacity (out);   // (Test Build 6, D8)
        if (s == "deviceMods") Ui2Test::deviceMods (out);     // (Test Build 6, WP8)
        if (s == "wp7Fx") Ui2Test::wp7Fx (out);               // (Test Build 6, WP7)
        if (s == "presetBrowsers") Ui2Test::presetBrowsers (out);   // (Test Build 6, WP9-11)
        if (s == "editorPresentation") Ui2Test::editorPresentation (out);
        if (s == "nativeEditors") Ui2Test::nativeEditors (out);
        if (s == "nativeFloating") Ui2Test::nativeFloating (out);
        if (s == "instrumentBackgroundLoad") Ui2Test::instrumentBackgroundLoad();
        if (s == "expandedEditorView") Ui2Test::expandedEditorView (out);
        if (s == "eqFxPages") Ui2Test::eqFxPages (out);
        if (s == "audioDevices") Ui2Test::audioDevices();   // (Windows candidate)
        if (s == "audioThread") Ui2Test::audioThread();   // (TB6 WP15: the WORKBENCH timing finding, run on its own under load)
        if (s == "macFeedback") Ui2Test::macFeedback (out);   // (Mac feedback MF-001..MF-006)
        if (s == "mf007Spectra") Ui2Test::mf007Spectra (out);   // (Mac feedback MF-007)
        if (s == "productionWorkflow") Ui2Test::productionWorkflow (out);   // (Production Workflow Programme)
        if (s == "instrumentWorkflow") Ui2Test::instrumentWorkflow (out);   // (CP21: items 28, 29, 41, 57, 32)
        if (s == "focusSweep") Ui2Test::focusSweep();   // (PW-WP1, item 38)
        if (s == "c11Focus") Ui2Test::c11Focus();       // (PW.4 C11)
        if (s == "c06LoadAsk") Ui2Test::c06LoadAsk();   // (PW.4 C06)
        if (s == "c07to10") Ui2Test::c07to10 (out);     // (PW.4 C07-C10)
        if (s == "modv4Map") Ui2Test::modv4Map (out);   // (MOD-V4 B)
        if (s == "modv4Floating") Ui2Test::modv4Floating (out);   // (MOD-V4 C)
        if (s == "pw6Shots") Ui2Test::pw6Shots (out);             // (PW.6)
        if (s == "m5Shots") Ui2Test::m5Shots (out);               // (M-5)
        if (s == "modv4D") Ui2Test::modv4D (out);                 // (MOD-V4 D)
        if (s == "item45") Ui2Test::item45 (out);                 // (Production Workflow item 45)
        if (s == "keys21") Ui2Test::keys21 (out);                 // (Production Workflow item 21: K1-K10)
        if (s == "triplets27") Ui2Test::triplets27 (out);         // (Production Workflow item 27, option 1)
        if (s == "mute24") Ui2Test::mute24 (out);                 // (Production Workflow item 24, option A)
        if (s == "patternLanes") Ui2Test::patternLanes (out);   // (PW-WP1, items 23 + 49)
        if (s == "cloneRange") Ui2Test::cloneRange (out);       // (PW-WP1, item 42)
        if (s == "fillCommands") Ui2Test::fillCommands (out);   // (PW-WP1, item 48)
        if (s == "songJumps") Ui2Test::songJumps (out);         // (PW-WP2, items 16 + 50)
        if (s == "shortcutInventory") Ui2Test::shortcutInventory (out);   // (PW-WP1, item 21: the audit's dump; not in the acceptance run)
        if (s == "fxLayoutValidation") Ui2Test::fxLayoutValidation();     // (Production Workflow item 1)
        if (s == "integratedEqFx") Ui2Test::integratedEqFx();             // (PG-021; M-5)
        if (s == "fxDeviceStandard") Ui2Test::fxDeviceStandard();   // (TB11; its rule changed by PW D1)
        line (juce::String (checks - failures) + " / " + juce::String (checks) + " PASSED (UI2_ONLY=" + s + ")" + (failures ? " - " + juce::String (failures) + " FAILED" : juce::String()));
        return failures == 0 ? 0 : 1;
    }
    prv_test::runGuardSection ("controls (21)"); Ui2Test::controls (21);
    prv_test::runGuardSection ("controls (22)"); Ui2Test::controls (22);
    prv_test::runGuardSection ("resizing"); Ui2Test::resizing();
    prv_test::runGuardSection ("dpi"); Ui2Test::dpi (out);
    prv_test::runGuardSection ("keyboard"); Ui2Test::keyboard();
    prv_test::runGuardSection ("dialogKeys"); Ui2Test::dialogKeys();
    prv_test::runGuardSection ("sequencer"); Ui2Test::sequencer();
    prv_test::runGuardSection ("arranger"); Ui2Test::arranger();
    prv_test::runGuardSection ("scrolling"); Ui2Test::scrolling();
    prv_test::runGuardSection ("audioDropdown"); Ui2Test::audioDropdown();
    prv_test::runGuardSection ("audioDevices"); Ui2Test::audioDevices();
    prv_test::runGuardSection ("integratedEqFx"); Ui2Test::integratedEqFx();
    prv_test::runGuardSection ("pagedViews"); Ui2Test::pagedViews();
    prv_test::runGuardSection ("liveCommands"); Ui2Test::liveCommands();
    prv_test::runGuardSection ("instrumentsAndPurge"); Ui2Test::instrumentsAndPurge();
    prv_test::runGuardSection ("editorTips"); Ui2Test::editorTips();
    prv_test::runGuardSection ("polarRevision2"); Ui2Test::polarRevision2();
    prv_test::runGuardSection ("focusAudit"); Ui2Test::focusAudit();
    prv_test::runGuardSection ("tableNav"); Ui2Test::tableNav();
    prv_test::runGuardSection ("tableBank"); Ui2Test::tableBank (out);
    prv_test::runGuardSection ("tableCommandEntry"); Ui2Test::tableCommandEntry();
    prv_test::runGuardSection ("fxDeviceStandard"); Ui2Test::fxDeviceStandard();
    prv_test::runGuardSection ("tremoloGate"); Ui2Test::tremoloGate (out);
    prv_test::runGuardSection ("modCapacity"); Ui2Test::modCapacity (out);
    prv_test::runGuardSection ("deviceMods"); Ui2Test::deviceMods (out);
    prv_test::runGuardSection ("wp7Fx"); Ui2Test::wp7Fx (out);
    prv_test::runGuardSection ("presetBrowsers"); Ui2Test::presetBrowsers (out);
    prv_test::runGuardSection ("automationManagement"); Ui2Test::automationManagement();
    prv_test::runGuardSection ("eqFxPages"); Ui2Test::eqFxPages (out);
    prv_test::runGuardSection ("polarGlow"); Ui2Test::polarGlow (out);
    prv_test::runGuardSection ("editorReproduction"); Ui2Test::editorReproduction();
    prv_test::runGuardSection ("editorPresentation"); Ui2Test::editorPresentation (out);
    prv_test::runGuardSection ("nativeEditors"); Ui2Test::nativeEditors (out);
    prv_test::runGuardSection ("nativeFloating"); Ui2Test::nativeFloating (out);   // (owner, 24 Dec 2026: the product's floating presentation on the real plug-ins)
    prv_test::runGuardSection ("instrumentBackgroundLoad"); Ui2Test::instrumentBackgroundLoad();
    prv_test::runGuardSection ("expandedEditorView"); Ui2Test::expandedEditorView (out);
    prv_test::runGuardSection ("macFeedback"); Ui2Test::macFeedback (out);   // (Mac feedback MF-001..MF-006, 14 Dec 2026)
    prv_test::runGuardSection ("productionWorkflow"); Ui2Test::productionWorkflow (out);   // (Production Workflow Programme, 20 Dec 2026)
    prv_test::runGuardSection ("instrumentWorkflow"); Ui2Test::instrumentWorkflow (out);   // (CP21: items 28, 29, 41, 57, 32)
    prv_test::runGuardSection ("focusSweep"); Ui2Test::focusSweep();                        // (PW-WP1, item 38)
    prv_test::runGuardSection ("c11Focus"); Ui2Test::c11Focus();                            // (PW.4 C11: the failed test 36)
    prv_test::runGuardSection ("c06LoadAsk"); Ui2Test::c06LoadAsk();                        // (PW.4 C06: the failed test 14)
    prv_test::runGuardSection ("c07to10"); Ui2Test::c07to10 (out);                          // (PW.4 C07-C10)
    prv_test::runGuardSection ("modv4Map"); Ui2Test::modv4Map (out);                        // (MOD-V4 B)
    prv_test::runGuardSection ("modv4Floating"); Ui2Test::modv4Floating (out);              // (MOD-V4 C)
    prv_test::runGuardSection ("m5Shots"); Ui2Test::m5Shots (out);                          // (M-5)
    prv_test::runGuardSection ("modv4D"); Ui2Test::modv4D (out);                            // (MOD-V4 D)
    prv_test::runGuardSection ("item45"); Ui2Test::item45 (out);                            // (Production Workflow item 45)
    prv_test::runGuardSection ("keys21"); Ui2Test::keys21 (out);                            // (Production Workflow item 21)
    prv_test::runGuardSection ("triplets27"); Ui2Test::triplets27 (out);                    // (Production Workflow item 27)
    prv_test::runGuardSection ("mute24"); Ui2Test::mute24 (out);                            // (Production Workflow item 24)
    prv_test::runGuardSection ("patternLanes"); Ui2Test::patternLanes (out);               // (PW-WP1, items 23 + 49)
    prv_test::runGuardSection ("cloneRange"); Ui2Test::cloneRange (out);                   // (PW-WP1, item 42)
    prv_test::runGuardSection ("fillCommands"); Ui2Test::fillCommands (out);               // (PW-WP1, item 48)
    prv_test::runGuardSection ("songJumps"); Ui2Test::songJumps (out);                     // (PW-WP2, items 16 + 50)
    prv_test::runGuardSection ("fxLayoutValidation"); Ui2Test::fxLayoutValidation();         // (Production Workflow item 1, CP1 review)
    prv_test::runGuardSection ("performance"); Ui2Test::performance();
    prv_test::runGuardSection ("audioThread"); Ui2Test::audioThread();
    line (juce::String (checks - failures) + " / " + juce::String (checks) + " PASSED" + (failures ? " - " + juce::String (failures) + " FAILED" : juce::String()));
    prv_test::runGuardSection ("end");
    out.getChildFile ("ui2_test.txt").replaceWithText (report);
    return failures == 0 ? 0 : 1;
}
