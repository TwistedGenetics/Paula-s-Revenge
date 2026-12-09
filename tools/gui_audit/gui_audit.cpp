// UI-0 evidence: running-application screenshots of every audited surface, per skin, headless (not part of the repo)
//   gui_audit <out-folder> <skin-id> [sizes]
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SongFile.h"
#include "engine/BuiltinSynths.h"
#include "engine/HelixSynth.h"
#include "engine/CraftySynth.h"
#include "ui/MixerPage.h"
#include "ui/modern/ModernGallery.h"
#include "ui/modern/ModernMainPreview.h"
#include <cstdio>
#include <cmath>

static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static juce::File outDir;
static void shot (juce::Component& c, const juce::String& name, float scale = 2.0f)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    auto f = outDir.getChildFile (name); f.deleteFile();
    juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    std::printf ("shot %s %dx%d\n", name.toRawUTF8(), img.getWidth(), img.getHeight());
}
// a song like the mock-ups': "AMEN DREAD", 174 BPM, speed 6, an AMEN BREAK sample, a REESE, 4 tracks of notes
static prv::Song mockSong()
{
    prv::Song s;
    s.name = "AMEN DREAD"; s.tempo = 174; s.speed = 6; s.numTracks = 8;
    auto& a = s.instruments[0]; a.name = "AMEN BREAK";
    a.data.resize (44100); uint32_t r = 7;
    for (int i = 0; i < 44100; ++i) { r = r * 1664525u + 1013904223u; const double e = std::exp (-(i % 5512) / 900.0); a.data[(size_t) i] = (int16_t) (e * (double) ((int) (r >> 17) - 16384)); }
    a.loopStart = 0; a.loopLength = 44100; a.volume = 40;
    prv::makeBuiltin (s.instruments[1], prv::kReeseKey); s.instruments[1].name = "REESE BASS";
    s.instruments[2].name = "HAT"; s.instruments[2].data = std::vector<int16_t> (a.data.begin(), a.data.begin() + 3000);
    s.instruments[3].name = "STAB"; s.instruments[3].data = std::vector<int16_t> (a.data.begin() + 5000, a.data.begin() + 12000);
    s.blocks.assign (3, prv::Block {});
    for (int b = 0; b < 3; ++b)
    {
        auto& bl = s.blocks[(size_t) b]; bl.lines = 64;
        for (int l = 0; l < 64; l += 2) bl.at (l, 0) = prv::Cell { 25, 1, 0x9, (uint8_t) (l * 4) };
        for (int l = 0; l < 64; l += 8) bl.at (l, 1) = prv::Cell { (uint8_t) (6 + (l / 8) % 3), 2, 0, 0 };
        for (int l = 4; l < 64; l += 16) bl.at (l, 2) = prv::Cell { 52, 3, 0xE, 0x01 };
        for (int l = 0; l < 64; ++l) bl.at (l, 3) = prv::Cell { 55, 4, 0xC, (uint8_t) (0x10 + (l % 4) * 0x0A) };
    }
    s.sequence = { 0, 1, 2, 1, 0, 0, 1, 2 };
    return s;
}
int main (int argc, char** argv)
{
    if (argc < 3) { std::printf ("usage: gui_audit <out> <skin> [sizes]\n"); return 2; }
    juce::ScopedJuceInitialiser_GUI init;
    outDir = juce::File (argv[1]); outDir.createDirectory();
    // (UI-1) the component gallery and the proposed main layout, drawn by the real components
    if (juce::String (argv[2]) == "gallery")
    {
        prv::ui::modern::GallerySheet sheet; sheet.setSize (1440, 940); pump (100); shot (sheet, "gallery_sheet.png");
        prv::ui::modern::GalleryStates states; states.setSize (1440, 1370); pump (100); shot (states, "gallery_states.png");
        return 0;
    }
    if (juce::String (argv[2]) == "layout")
    {
        for (auto look : { prv::ui::modern::Look::Mutator, prv::ui::modern::Look::Polar })
        {
            const juce::String n = look == prv::ui::modern::Look::Polar ? "polar" : "mutator";
            prv::ui::modern::MainPreview mp (look);
            const int dims[][2] = { { 1440, 940 }, { 1280, 800 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } };
            for (auto& d : dims)
            {
                mp.setSize (d[0], d[1]); pump (50);
                shot (mp, "layout_" + n + "_" + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png", d[0] == 1440 ? 2.0f : 1.0f);
            }
        }
        return 0;
    }
    const int skin = std::atoi (argv[2]);
    const bool sizes = argc > 3;
    const bool still = argc > 4 || std::getenv ("GA_STILL") != nullptr;   // (no playback: a still window, for pixel comparisons between builds)
    auto proc = std::make_unique<PaulaProcessor>();
    proc->prepareToPlay (48000, 480);
    proc->replaceSong (mockSong());
    proc->updateMixerEffects();
    auto ed = std::unique_ptr<PaulaEditor> (dynamic_cast<PaulaEditor*> (proc->createEditor()));
    ed->setSize (1440, 940);
    // (Beta 3.1) GA_SIZE=WxH: the window at another size, for looking at the new controls at more than one
    if (const char* sz = std::getenv ("GA_SIZE")) { const auto t = juce::StringArray::fromTokens (sz, "x", ""); if (t.size() == 2) ed->setSize (t[0].getIntValue(), t[1].getIntValue()); }
    ed->setSkin (skin);
    auto& st = proc->editorState;
    st.instrument = 0; st.line = 19; st.track = 1;
    st.fourTrackView = false;   // (BIG VIEW off, as in the accepted UI-1 renders: as many tracks as the width holds)
    ed->refreshAll(); pump (300);
    // play a little so the meters and spectrum carry real analysis data
    auto play = [&] (int blocks)
    {
        if (still) return;
        proc->withLock ([&] { proc->player.playSong (5); });
        juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
        for (int i = 0; i < blocks; ++i) { b.clear(); proc->processBlock (b, m); if (i % 4 == 3) { ed->refreshMeters(); pump (1); } }
    };
    play (200);
    shot (*ed, "01_main.png");
    if (std::getenv ("GA_BETA31") != nullptr)
    {
        // (Beta 3.1) for looking at: the track banks bar, the focus outline, a drag's destination marker, the notes
        using F = PaulaProcessor::FocusSection;
        proc->withLock ([&] { proc->song.numTracks = 16; proc->song.sections = { { 0, "INTRO" }, { 2, "VERSE" }, { 4, "DROP" } }; });
        st.track = 9; ed->refreshAll(); ed->resized(); pump (100);
        ed->setFocusSection (F::Sequence); pump (50);
        shot (*ed, "b31_banks_focus_sequence.png");
        st.fourTrackView = true; st.track = 13; ed->refreshAll(); ed->resized(); ed->setFocusSection (F::Block); pump (100);
        shot (*ed, "b31_bigview_banks_focus_block.png");
        st.fourTrackView = false; st.track = 0; proc->withLock ([&] { proc->song.numTracks = 8; });
        ed->setLane (true); ed->refreshAll(); ed->resized(); pump (100);
        ed->setFocusSection (F::Arranger);
        {
            auto& lane = ed->getLane();
            const auto c = lane.columnRect (4), to = lane.columnRect (1);
            const juce::Point<float> from (c.getCentreX(), c.getBottom() - 30.0f), dest (to.getX() + 2.0f, c.getBottom() - 30.0f);
            auto ev = [&] (juce::Point<float> at, bool drag) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier), 0, 0, 0, 0, 0, &lane, &lane, juce::Time::getCurrentTime(), from, juce::Time::getCurrentTime(), 1, drag); };
            lane.mouseDown (ev (from, false)); lane.mouseDrag (ev (dest, true)); pump (50);
            shot (*ed, "b31_arranger_drag_focus.png");
            lane.mouseUp (ev (from, true));
        }
        ed->setLane (false); ed->setFocusSection (F::Page);
        {
            // the preset control on a built-in synth's page; AUTOSAVE OFF in the title
            const bool was = ed->autosaveOn();
            ed->setAutosaveOn (false);
            proc->withLock ([&] { prv::makeBuiltin (proc->song.instruments[5], prv::kHelixKey); proc->song.instruments[5].name = "HELIX"; });
            proc->updateMixerEffects();
            st.instrument = 5; ed->setView (PaulaProcessor::EditorState::View::Engine); ed->refreshAll(); pump (150);
            shot (*ed, "b31_preset_control_autosave_off.png");
            ed->setAutosaveOn (was);
            ed->setView (PaulaProcessor::EditorState::View::Pattern); st.instrument = 0; ed->refreshAll(); pump (100);
        }
        ed->openNotes (true); pump (100);
        ed->getNotes().addFeedbackEntry ("BUG"); pump (50);
        shot (*ed, "b31_feedback_notes.png");
        ed->openNotes (false); pump (100);
        shot (*ed, "b31_song_notes.png");
        return 0;
    }
    if (std::getenv ("GA_BETA3") != nullptr)
    {
        // (Beta 3) the ARRANGER open with a section highlighted, and the paged block views - for looking at, not for comparison
        proc->withLock ([&] { proc->song.sections = { { 0, "INTRO" }, { 2, "VERSE" }, { 4, "DROP" } }; });
        ed->setLane (true); st.seqAnchor = 2; st.seqPos = 3; st.seqSelCursor = 3; st.block = proc->song.safeBlock (proc->song.sequence[3]); ed->refreshAll(); pump (100);
        shot (*ed, "b3_arranger.png");
        ed->setLane (false);
        for (int d : { 1, 2, 4, 8 }) { st.blockView = d; st.line = 19; ed->refreshAll(); ed->resized(); ed->repaint(); pump (100); shot (*ed, ("b3_view_" + std::to_string (d) + ".png").c_str()); }
        return 0;
    }
    if (sizes)
    {
        const int dims[][2] = { { 1280, 800 }, { 1440, 940 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } };
        for (auto& d : dims) { ed->setSize (d[0], d[1]); pump (300); play (40); shot (*ed, juce::String ("size_") + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png", 1.0f); }
        ed->setSize (1440, 940); pump (300);
        return 0;
    }
    ed->setView (PaulaProcessor::EditorState::View::Mixer); pump (300); play (60);
    shot (*ed, "02_mixer.png");
    ed->getMixer().openEffect (prv::returnSlot (0, 0)); pump (300);
    shot (*ed, "03_effect_editor.png");
    ed->getMixer().showMods (0); pump (300);
    shot (*ed, "04_modulation.png");
    ed->setView (PaulaProcessor::EditorState::View::Pattern); pump (200);
    st.showAutomation = true; ed->refreshAll(); ed->resized(); pump (300);
    shot (*ed, "05_automation.png");
    st.showAutomation = false;
    const std::pair<const char*, const char*> synths[] = { { prv::kSubKey, "06_synth_sub.png" }, { prv::kHelixKey, "07_synth_helix.png" }, { prv::kCraftyKey, "08_synth_crafty.png" } };
    int ins = 8;
    for (auto& [key, name] : synths)
    {
        st.instrument = ins++; ed->refreshAll(); ed->makeBuiltinSynth (key); pump (600);
        shot (*ed, name);
    }
    st.instrument = 0; ed->setView (PaulaProcessor::EditorState::View::SampleEdit); ed->refreshAll(); pump (400);
    shot (*ed, "09_sample_editor.png");
    ed->setView (PaulaProcessor::EditorState::View::Pattern); ed->refreshAll(); pump (200);
    ed->showLoadMenu(); pump (300);
    shot (*ed, "10_dialog_load.png");
    ed->getChoice().choose (-1); pump (200);
    return 0;
}
