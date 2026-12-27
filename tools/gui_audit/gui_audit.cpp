// UI-0 evidence: running-application screenshots of every audited surface, per skin, headless (not part of the repo)
//   gui_audit <out-folder> <skin-id> [sizes]
#include <cstdlib>
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "BouncePoc.h"
#include "engine/MixRouting.h"
#include "PluginEditor.h"
#include "SongFile.h"
#include "engine/BuiltinSynths.h"
#include "engine/HelixSynth.h"
#include "engine/CraftySynth.h"
#include "ui/MixerPage.h"
#include "ui/DeviceModPanel.h"
#include "engine/DeviceMods.h"
#include "engine/Modulation.h"
#include "ui/modern/ModernGallery.h"
#include "ui/modern/ModernMainPreview.h"
#include <cstdio>
#include <cmath>

static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static juce::File outDir;
static void shot (juce::Component& c, const juce::String& name, float scale = -1.0f)
{
    // (Beta 3.1) GA_SCALE: the scale of shots that don't ask for one (default 2: Retina)
    if (scale <= 0.0f) { const char* e = std::getenv ("GA_SCALE"); scale = e != nullptr && std::atof (e) > 0.0 ? (float) std::atof (e) : 2.0f; }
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
    // (NEW-091, 26 Dec 2026) the app looks at plug-ins in helper copies of the program it runs in (--prv-scan). In a test program that copy ran the whole test again,
    // which scanned again...: on a Mac, which always has plug-ins to look at, they piled up until the machine stopped answering. A helper finds nothing and ends
    for (int i = 1; i < argc; ++i) if (juce::String (argv[i]) == "--prv-scan") return 0;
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
    // (Production Workflow PW08, CP13 review priority 1) the bounce modes' POLAR proof of concept, before the final integration
    if (juce::String (argv[2]) == "pw08poc")
    {
        prv::poc::BouncePoc poc;
        struct Case { const char* name; int mode, what, variant; double progress; };
        const Case cases[] = { { "1_mode_c_safe", 2, 1, 0, -1 }, { "2_mode_c_used_outside", 2, 1, 1, -1 }, { "3_mode_c_note_started_mod", 2, 1, 2, -1 },
                               { "4_mode_b_not_copied", 1, 1, 0, -1 }, { "5_mode_a", 0, 1, 0, -1 }, { "6_rendering", 0, 1, 0, 0.46 } };
        for (const auto& c : cases)
            for (auto d : { std::pair<int, int> { 1440, 940 }, std::pair<int, int> { 2560, 1440 } })
            {
                poc.mode = c.mode; poc.what = c.what; poc.variant = c.variant; poc.progress = c.progress;
                poc.setSize (d.first, d.second); pump (30);
                shot (poc, juce::String ("pw08_bounce_poc_") + c.name + "_" + juce::String (d.first) + "x" + juce::String (d.second) + ".png", 1.0f);
            }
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
    prv::ui::Theme::retiredSkins = skin != 22; ed->setSkin (skin);   // (POLAR only: the others for the archive and their own checks)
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
    if (const char* mf7 = std::getenv ("GA_MF007"))
    {
        // (MF-007) the spectrum displays after the sound stops - the same run on the code before and after gives the pairs: PARAMS'
        // filter spectrum, the instrument's EQ and the main strip, while a note of instrument 01 plays and after 3 s of silence (the
        // player stopped, nothing sounding: no blocks, its taps still; the screen's timers running)
        using V = PaulaProcessor::EditorState::View;
        const juce::String pre (mf7);
        auto& st2 = proc->editorState;
        juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m;
        auto render = [&] (int blocks) { for (int i = 0; i < blocks; ++i) { b.clear(); proc->processBlock (b, m); if (i % 3 == 2) { ed->refreshMeters(); pump (30); } } };
        auto note = [&]
        {
            proc->withLock ([&] { proc->player.stop(); proc->player.jamNoteOn (37, 0); });
            render (60);
            proc->withLock ([&] { proc->player.jamNoteOff (37); });
            render (30);
        };
        const int dims[][2] = { { 1440, 940 }, { 2560, 1440 } };
        for (auto& d : dims)
        {
            const juce::String sz = juce::String (d[0]) + "x" + juce::String (d[1]);
            ed->setSize (d[0], d[1]); pump (150);
            st2.instrument = 0;
            proc->withLock ([&] { auto& in = proc->song.instruments[0]; in.filter = prv::FilterType::LowPass; in.cutoff = 2400.0f; in.resonance = 0.34f; });
            ed->setView (V::Params); ed->getParams().refresh(); pump (150);
            note(); shot (*ed, pre + "_params_playing_" + sz + ".png", 1.0f);
            pump (3000); shot (*ed, pre + "_params_silence3s_" + sz + ".png", 1.0f);
            ed->getInstruments().openEqFx(); pump (100);
            auto& mx = ed->getMixer();
            mx.openInstrumentEq (0); pump (150);
            note(); shot (*ed, pre + "_eq_playing_" + sz + ".png", 1.0f);
            pump (3000); shot (*ed, pre + "_eq_silence3s_" + sz + ".png", 1.0f);
            ed->setView (V::Pattern); ed->refreshAll(); pump (150);
            note(); shot (*ed, pre + "_pattern_playing_" + sz + ".png", 1.0f);
            pump (3000); shot (*ed, pre + "_pattern_silence3s_" + sz + ".png", 1.0f);
        }
        // (after the change) PARAMS while the note is held, at every size; with PANELS off (its FILTER SPECTRUM band), held and 3 s after
        auto clickKey = [&] (const juce::String& text)
        {
            std::function<bool (juce::Component&)> find = [&] (juce::Component& c)
            {
                if (auto* bt = dynamic_cast<juce::Button*> (&c)) if (bt->isVisible() && bt->getButtonText() == text) { bt->triggerClick(); return true; }
                for (auto* ch : c.getChildren()) if (find (*ch)) return true;
                return false;
            };
            const bool found = find (*ed); pump (150); return found;
        };
        auto held = [&] { proc->withLock ([&] { proc->player.stop(); proc->player.jamNoteOn (37, 0); }); render (60); };
        auto release = [&] { proc->withLock ([&] { proc->player.jamNoteOff (37); }); render (30); };
        const int all[][2] = { { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 2560, 1440 } };
        for (auto& d : all)
        {
            const juce::String sz = juce::String (d[0]) + "x" + juce::String (d[1]);
            ed->setSize (d[0], d[1]); pump (150);
            ed->setView (V::Params); ed->getParams().refresh(); pump (150);
            held(); shot (*ed, pre + "_params_held_" + sz + ".png", 1.0f); release();
            if (d[0] == 1440 || d[0] == 2560)
            {
                if (! clickKey ("PANELS")) std::printf ("(PANELS key not found)\n");
                ed->setView (V::Params); ed->getParams().refresh(); pump (150);
                held(); shot (*ed, pre + "_params_nopanels_held_" + sz + ".png", 1.0f); release();
                pump (3000); shot (*ed, pre + "_params_nopanels_silence3s_" + sz + ".png", 1.0f);
                clickKey ("PANELS");
            }
        }
        return 0;
    }
    if (const char* mf = std::getenv ("GA_MACFB"))
    {
        // (Mac feedback MF-001..MF-006, 14 Dec 2026) POLAR before / after: the same run on the code before (b3.1/checkpoint-7) and on
        // the Mac candidate gives the pairs - the mixer's track views, PARAMS (filter off / on), the EQ page's spectrum fed the same
        // test signal, the transport while SONG / BLOCK play, the MORPH FILTER page, a modulated effect - at the four sizes the
        // brief names. Only public calls and keys found by their words, so it runs on both. GA_MACFB=<file prefix>
        using V = PaulaProcessor::EditorState::View;
        const juce::String pre (mf);
        const bool after = std::getenv ("GA_MACFB_AFTER") != nullptr;
        auto findKey = [] (juce::Component& root, std::function<bool (const juce::String&)> wanted) -> prv::ui::PixButton*
        {
            std::function<prv::ui::PixButton* (juce::Component&)> walk = [&] (juce::Component& c) -> prv::ui::PixButton*
            {
                for (auto* ch : c.getChildren())
                {
                    if (auto* b = dynamic_cast<prv::ui::PixButton*> (ch)) if (b->isVisible() && wanted (b->getButtonText().toUpperCase())) return b;
                    if (auto* f = walk (*ch)) return f;
                }
                return nullptr;
            };
            return walk (root);
        };
        auto click = [&] (juce::Component& root, std::function<bool (const juce::String&)> wanted, const char* what)
        {
            if (auto* b = findKey (root, wanted)) { if (b->onClick) b->onClick(); else b->triggerClick(); pump (120); return true; }
            std::printf ("MACFB: no key for %s\n", what);
            return false;
        };
        // 16 tracks, every one with a note, so all the meters move
        proc->withLock ([&]
        {
            auto& s = proc->song;
            s.numTracks = 16;
            for (int t = 0; t < 16; ++t) { s.trackNames[(size_t) t] = juce::String ("TRK" + juce::String (t + 1)).toStdString(); }
            for (auto& bl : s.blocks) for (int l = 0; l < 64; l += 4) for (int t = 4; t < 16; ++t) bl.at (l, t) = prv::Cell { (uint8_t) (25 + (t % 5) * 3), (uint8_t) (1 + t % 4), 0, 0 };
        });
        // the test signal for the EQ page: two low tones 5 Hz apart, a bass, a mid, a top, and noise
        std::vector<float> sig (16384);
        {
            uint32_t rr = 99;
            for (int i = 0; i < (int) sig.size(); ++i)
            {
                rr = rr * 1664525u + 1013904223u;
                const double t = i / 48000.0, tp = 2.0 * 3.141592653589793 * t;
                sig[(size_t) i] = (float) (0.25 * std::sin (tp * 50.0) + 0.25 * std::sin (tp * 55.0) + 0.12 * std::sin (tp * 110.0) + 0.06 * std::sin (tp * 440.0)
                                          + 0.04 * std::sin (tp * 2500.0) + 0.02 * std::sin (tp * 9000.0) + 0.01 * ((double) (rr >> 8) / 16777216.0 - 0.5));
            }
        }
        const int dims[][2] = { { 1024, 700 }, { 1280, 800 }, { 1440, 940 }, { 2560, 1440 } };
        for (auto& d : dims)
        {
            const juce::String sz = juce::String (d[0]) + "x" + juce::String (d[1]);
            ed->setSize (d[0], d[1]); pump (150);
            // the transport: SONG playing, then BLOCK
            st.view = V::Pattern; ed->setView (V::Pattern); ed->refreshAll(); pump (100);
            ed->clickPlay (true); play (40); ed->refreshMeters(); pump (60);
            shot (*ed, pre + "_transport_song_" + sz + ".png", 1.0f);
            ed->clickPlay (false); play (20); ed->refreshMeters(); pump (60);
            shot (*ed, pre + "_transport_block_" + sz + ".png", 1.0f);
            if (after)
            {
                // (POLAR) the sequencer's 16 tracks: 16 CH beside the side panels, then FULL at the window's width, then 1-8 again
                using PE = prv::ui::PatternEditor;
                ed->getPattern().setAllTracks (PE::kAll16Ch); ed->resized(); play (20); ed->refreshMeters(); pump (80);
                shot (*ed, pre + "_seq_16ch_" + sz + ".png", 1.0f);
                ed->getPattern().setAllTracks (PE::kAllFull); ed->resized(); play (20); ed->refreshMeters(); pump (80);
                shot (*ed, pre + "_seq_full_" + sz + ".png", 1.0f);
                ed->getPattern().setAllTracks (PE::kAllOff); ed->resized(); pump (60);
            }
            proc->withLock ([&] { proc->player.playSong (0); });
            // the mixer: tracks 1-8, 9-16 and (after) ALL 16
            ed->setView (V::Mixer); pump (120);
            auto& mx = ed->getMixer();
            mx.showStrips(); play (60); ed->refreshMeters(); pump (80);
            click (mx, [] (const juce::String& t) { return t == "1-8" || t.contains ("TRACKS 1-"); }, "tracks 1-8");
            play (20); ed->refreshMeters(); pump (60);
            shot (*ed, pre + "_mixer_1-8_" + sz + ".png", 1.0f);
            click (mx, [] (const juce::String& t) { return t == "9-16" || t.contains ("TRACKS 9-"); }, "tracks 9-16");
            play (20); ed->refreshMeters(); pump (60);
            shot (*ed, pre + "_mixer_9-16_" + sz + ".png", 1.0f);
            if (after && click (mx, [] (const juce::String& t) { return t.startsWith ("ALL"); }, "ALL 16"))
            {
                play (20); ed->refreshMeters(); pump (60);
                shot (*ed, pre + "_mixer_all16_" + sz + ".png", 1.0f);
                click (mx, [] (const juce::String& t) { return t == "1-8"; }, "tracks 1-8");
            }
            // PARAMS of the sample instrument: the filter OFF, then LOW
            st.instrument = 0;
            proc->withLock ([&] { proc->song.instruments[0].filter = prv::FilterType::Off; });
            ed->setView (V::Params); ed->getParams().refresh(); pump (150);
            shot (*ed, pre + "_params_filter_off_" + sz + ".png", 1.0f);
            proc->withLock ([&] { auto& in = proc->song.instruments[0]; in.filter = prv::FilterType::LowPass; in.cutoff = 2400.0f; in.resonance = 0.34f; });
            ed->getParams().refresh(); pump (150);
            shot (*ed, pre + "_params_filter_low_" + sz + ".png", 1.0f);
            proc->withLock ([&] { proc->song.instruments[0].filter = prv::FilterType::Off; });
            // the instrument's EQ page with a point or two and the spectrum fed the test signal
            proc->withLock ([&]
            {
                auto& eq = proc->song.instruments[0].eq;
                eq = {};
                eq.band[0] = { true, true, prv::EqType::HighPass, 40.0f, 0.0f, 1.0f };
                eq.band[1] = { true, true, prv::EqType::Bell, 180.0f, -5.0f, 1.4f };
                eq.band[2] = { true, true, prv::EqType::Bell, 900.0f, 6.0f, 0.8f };
                eq.band[3] = { true, true, prv::EqType::HighShelf, 6000.0f, 3.0f, 1.0f };
            });
            ed->getInstruments().openEqFx(); pump (100);
            mx.openInstrumentEq (0); pump (150);
            for (int k = 0; k < 24; ++k) mx.eqGraphView().feedSpectrum (sig.data(), (int) sig.size());
            pump (60);
            shot (*ed, pre + "_eq_spectrum_" + sz + ".png", 1.0f);
            shot (mx.eqGraphView(), pre + "_eqgraph_" + sz + ".png", 1.0f);
            // the MORPH FILTER page (after: each LFO SHAPE), and a modulated effect (an LFO on MORPH and FREQ)
            proc->withLock ([&] { prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::Morph); });
            proc->updateMixerEffects();
            ed->getInstruments().openEqFx(); pump (80);
            mx.openEffect (prv::instrumentSlot (0, 0)); pump (150);
            shot (*ed, pre + "_morph_" + sz + ".png", 1.0f);
            if (after)
                for (int shp = 1; shp < 6; ++shp)
                {
                    proc->withLock ([&] { proc->song.mixer.slot (prv::instrumentSlot (0, 0)).p[11] = (float) shp / 5.0f; proc->song.mixer.morphShapeOn = true; });
                    mx.refresh(); pump (80);
                    shot (*ed, pre + "_morph_shape" + juce::String (shp) + "_" + sz + ".png", 1.0f);
                }
            proc->withLock ([&]
            {
                auto& sl = proc->song.mixer.slot (prv::instrumentSlot (0, 0));
                sl.p[11] = 0.0f;
                auto& m = proc->song.mixer.mods.mod[0];
                prv::initModulator (m, prv::ModSource::Lfo);
                m.route[0].target = prv::instrumentSlot (0, 0); m.route[0].param = 1; m.route[0].amount = 0.4f;
                m.route[1].target = prv::instrumentSlot (0, 0); m.route[1].param = 2; m.route[1].amount = -0.25f;
            });
            proc->updateMixerEffects();
            proc->withLock ([&] { proc->player.playSong (0); });
            mx.refresh(); play (90); mx.tick(); ed->refreshMeters(); pump (80);
            shot (*ed, pre + "_modulated_fx_" + sz + ".png", 1.0f);
            proc->withLock ([&] { proc->song.mixer.mods.mod[0] = prv::Modulator {}; prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::None); });
            proc->updateMixerEffects();
            ed->setView (V::Pattern); pump (60);
        }
        return 0;
    }
    // (PW owner-testing corrections, 22 Dec 2026) the screens they change, the same run before and after: GA_PW15=<prefix>
    //   the main mixer (1-8, 9-16, ALL 16; tracks 1-2 into groups 1 and 3), the GROUPS page, track 1's channel EQ page, an effect's
    //   page with a modulator moving it - at the window size the run is given (GA_SIZE)
    if (const char* pw15 = std::getenv ("GA_PW15"))
    {
        using V = PaulaProcessor::EditorState::View;
        const juce::String pre (pw15);
        const juce::String sz = juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight());
        auto& mx = ed->getMixer();
        proc->withLock ([&]
        {
            proc->song.numTracks = 16;   // (all three strip views)
            auto& m = proc->song.mixer;
            m.group[0].name = "DRUMS"; m.group[2].name = "PADS";
            prv::mixroute::setTrackDest (m, 0, 1); prv::mixroute::setTrackDest (m, 1, 3);
            m.ch[0].eq.add (120.0f, 4.0f); m.ch[0].eq.add (3500.0f, -3.0f);
            prv::initFxSlot (m.slot (prv::trackSlot (0, 0)), prv::FxType::Filter);
            auto& md = m.mods.mod[0];
            prv::initModulator (md, prv::ModSource::Lfo);
            md.route[0].target = prv::trackSlot (0, 0); md.route[0].param = 0; md.route[0].amount = 0.4f; md.route[0].name = "TRACK 1 FILTER: CUTOFF";
            prv::fxid::ensure (proc->song);
        });
        proc->updateMixerEffects();
        ed->setView (V::Mixer); ed->refreshAll(); pump (120);
        const char* views[3] = { "1-8", "9-16", "all16" };
        for (int v = 0; v < 3; ++v) { mx.setStripView (v); mx.refresh(); play (20); mx.tick(); pump (60); shot (*ed, pre + "_mixer_" + views[v] + "_" + sz + ".png", 1.0f); }
        mx.setStripView (0); pump (30);
        ed->openGroups(); pump (120);
        shot (*ed, pre + "_groups_" + sz + ".png", 1.0f);
        ed->getGroups().close(); pump (30);
        ed->setView (V::Mixer); mx.openChannel (0); pump (120);
        shot (*ed, pre + "_channel_eq_" + sz + ".png", 1.0f);
        mx.openEffect (prv::trackSlot (0, 0)); pump (150);
        shot (*ed, pre + "_effect_modulated_" + sz + ".png", 1.0f);
        return 0;
    }
    // (CP16 review s5) FULL and FADERS, measured: GA_PW17=<prefix> - the main mixer (1-8, 9-16, ALL 16) and the GROUPS view in both modes at
    // the run's window size (GA_SIZE), and a line per view: the fader's travel (its whole range, px), its meter's height, an insert row's
    // height, in logical px and in layout units (Theme::px) - on Linux one logical px is one screenshot px (device scale 1)
    // (CP16 review s8) the BOUNCE dialog in the app on the PW08 demonstration song: GA_PW17B=<prefix> - A, B, C (safe), C used elsewhere
    // (waiting for the choice, then CLONE AND REMAP chosen), the highlighted notes, a group - at the run's window size
    if (const char* pb = std::getenv ("GA_PW17B"))
    {
        const juce::String pre (pb);
        const juce::String sz = juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight());
        auto& bp = ed->getBouncePanel();
        auto load = [&] (int variant)
        {
            auto s = prv::poc::bounceDemoSong (variant);
            s->mixer.trackDest[0] = 1; s->mixer.group[0].name = "LOWS";
            proc->exchangeSong (*s); proc->updateMixerEffects(); ed->refreshAll(); pump (30);
            ed->askBounce(); bp.open (0, 0, 15, 0, 2, true, 0); pump (30);
        };
        auto snap = [&] (const juce::String& n) { pump (30); shot (*ed, pre + "_" + n + "_" + sz + ".png", 1.0f); };
        load (0); bp.setWhat (1); bp.setInstrument (0);
        bp.setMode (0); snap ("1_mode_a");
        bp.setMode (1); snap ("2_mode_b");
        bp.setMode (2); snap ("3_mode_c_safe");
        load (1); bp.setWhat (1); bp.setInstrument (0); bp.setMode (2); snap ("4_mode_c_used_elsewhere");
        bp.setRemap (0); snap ("5_mode_c_clone_chosen");
        load (0); bp.setWhat (0); snap ("6_highlighted_notes");
        bp.setWhat (2); bp.setGroup (0); snap ("7_group");
        return 0;
    }
    // (CP17 review s9) RENDER WAV's THE HIGHLIGHTED RANGE: GA_PW18R=<prefix> - the RENDER WAV choice before (its two choices, drawn by the
    // same ChoiceBox) and after (the third), the range panel (lines 00-15 of tracks 1-3 on the PW08 song), its options changed, and rendering
    if (const char* pr = std::getenv ("GA_PW18R"))
    {
        const juce::String pre (pr);
        const juce::String sz = juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight());
        auto snap = [&] (const juce::String& n) { pump (30); shot (*ed, pre + "_" + n + "_" + sz + ".png", 1.0f); };
        auto s = prv::poc::bounceDemoSong (0);
        s->mixer.trackDest[0] = 1; s->mixer.group[0].name = "LOWS";
        proc->exchangeSong (*s); proc->updateMixerEffects(); ed->refreshAll(); pump (30);
        ed->getChoice().show (*ed, "RENDER WAV", { "SONG (ONE WAV FILE)", "STEMS (A WAV PER TRACK)" }, [] (int) {});
        snap ("0_before_render_wav_choice");
        ed->getChoice().setVisible (false); pump (10);
        ed->exportWav(); snap ("1_after_render_wav_choice");
        ed->getChoice().setVisible (false); pump (10);
        ed->getPattern().selectRange (0, 15, 0, 0, 2, 0);
        ed->askRangeExport();
        auto& rp = ed->getRangeExportPanel();
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ga_range");
        tmp.deleteRecursively(); tmp.createDirectory();
        rp.setBase (tmp.getChildFile ("bass part.wav"));
        snap ("2_range_panel");
        rp.setRate (2); rp.setBits (2); snap ("3_range_48k_32bit");
        rp.holdForTest->store (true); rp.exportNow(); pump (60); snap ("4_range_rendering");
        rp.cancel(); rp.holdForTest->store (false);
        for (int i = 0; i < 600 && rp.jobPending(); ++i) pump (5);
        snap ("5_range_cancelled");
        tmp.deleteRecursively();
        return 0;
    }
    // (CP19 review s2) a render whose plug-in doesn't come back from a block: GA_PW20S=<prefix> - the BOUNCE dialog rendering with a
    // stalled probe plug-in ("STUCK FX", released by this tool), CANCEL pressed and 2.6 s later, then the probe released
    if (const char* ps = std::getenv ("GA_PW20S"))
    {
        const juce::String pre (ps);
        const juce::String sz = juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight());
        auto snap = [&] (const juce::String& n) { pump (30); shot (*ed, pre + "_" + n + "_" + sz + ".png", 1.0f); };
        auto open = std::make_shared<std::atomic<bool>> (false);
        auto entered = std::make_shared<std::atomic<int>> (0);
        struct StallFx : prv::Effect
        {
            std::shared_ptr<std::atomic<bool>> open; std::shared_ptr<std::atomic<int>> entered;
            StallFx (std::shared_ptr<std::atomic<bool>> o, std::shared_ptr<std::atomic<int>> e) : open (std::move (o)), entered (std::move (e)) {}
            void prepare (double) override {}
            void reset() override {}
            void process (float*, float*, int, const float*, double) override
            {
                const double t0 = juce::Time::getMillisecondCounterHiRes();
                if (entered->fetch_add (1) == 0)   // (the first block stalls until released - at most 60 s, so nothing hangs for good)
                    while (! open->load() && juce::Time::getMillisecondCounterHiRes() - t0 < 60000.0) juce::Thread::sleep (1);
            }
        };
        auto s = prv::poc::bounceDemoSong (0);
        { auto& sl = s->mixer.inst[0][1]; sl = prv::FxSlot {}; sl.type = prv::FxType::Plugin; sl.pluginKey = "PRV STUCK"; sl.pluginName = "STUCK FX"; prv::fxid::ensure (*s); }
        proc->exchangeSong (*s); proc->updateMixerEffects(); ed->refreshAll(); pump (30);
        ed->askBounce();
        auto& bp = ed->getBouncePanel();
        bp.open (0, 0, 15, 0, 2, true, 0);
        bp.setWhat (1); bp.setInstrument (0); bp.setMode (0);
        bp.testPluginFactory = [open, entered] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<StallFx> (open, entered); };
        bp.bounce();
        for (int i = 0; i < 400 && entered->load() == 0; ++i) { juce::Thread::sleep (5); pump (1); }
        snap ("0_rendering_plugin_stalled");
        bp.cancel();
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        while (juce::Time::getMillisecondCounterHiRes() - t0 < 2600.0) { juce::Thread::sleep (10); pump (1); }
        snap ("1_cancel_pressed_2s_later");
        open->store (true);
        for (int i = 0; i < 2000 && bp.jobPending(); ++i) { juce::Thread::sleep (2); pump (1); }
        snap ("2_plugin_released");
        bp.testPluginFactory = nullptr;
        bp.setVisible (false);
        // the same in RENDER THE RANGE
        open->store (false); entered->store (0);
        ed->getPattern().selectRange (0, 15, 0, 0, 2, 0);
        ed->askRangeExport();
        auto& rp = ed->getRangeExportPanel();
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("prv_ga_stall");
        tmp.deleteRecursively(); tmp.createDirectory();
        rp.setBase (tmp.getChildFile ("bass part.wav"));
        rp.testPluginFactory = [open, entered] (int, const prv::FxSlot&, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<StallFx> (open, entered); };
        rp.exportNow();
        for (int i = 0; i < 400 && entered->load() == 0; ++i) { juce::Thread::sleep (5); pump (1); }
        rp.cancel();
        const double t1 = juce::Time::getMillisecondCounterHiRes();
        while (juce::Time::getMillisecondCounterHiRes() - t1 < 2600.0) { juce::Thread::sleep (10); pump (1); }
        snap ("3_range_cancel_pressed_2s_later");
        open->store (true);
        for (int i = 0; i < 2000 && rp.jobPending(); ++i) { juce::Thread::sleep (2); pump (1); }
        rp.testPluginFactory = nullptr;
        tmp.deleteRecursively();
        return 0;
    }
    // (CP18 review s2 / s3) the DUCK panel: GA_PW19D=<prefix> - kick (track 1) triggering, tracks 5-6 in group 3 "BASS"; the panel with the
    // bass tracks ducked (as before groups could be), then (after) the group ducked, a refused choice, and LINE UP where it applies
    if (const char* pd = std::getenv ("GA_PW19D"))
    {
        using V = PaulaProcessor::EditorState::View;
        const juce::String pre (pd);
        const juce::String sz = juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight());
        auto& mx = ed->getMixer();
        proc->withLock ([&]
        {
            proc->song.numTracks = 8;
            auto& m = proc->song.mixer;
            m.group[2].name = "BASS";
            prv::mixroute::setTrackDest (m, 4, 3); prv::mixroute::setTrackDest (m, 5, 3);
            m.duck.from = 1u << 0; m.duck.to = (1u << 4) | (1u << 5);
        });
        proc->updateMixerEffects();
        ed->setView (V::Mixer); ed->refreshAll(); pump (60);
        mx.showGroupsView (false); mx.setStripView (0);
        mx.setDuckPanel (true); mx.refresh(); pump (60);
        shot (*ed, pre + "_0_tracks_ducked_" + sz + ".png", 1.0f);
        mx.toggleDuckTrack (false, 4); mx.toggleDuckTrack (false, 5); mx.toggleDuckGroup (2); mx.refresh(); pump (60);
        shot (*ed, pre + "_1_group_ducked_" + sz + ".png", 1.0f);
        mx.setTrackDestination (0, 3); mx.refresh(); pump (60);   // (the kick into the ducked BASS group: refused, the status says why)
        shot (*ed, pre + "_2_refused_" + sz + ".png", 1.0f);
        proc->withLock ([&] { proc->song.mixer.duck.aligned = false; prv::initFxSlot (proc->song.mixer.slot (prv::trackSlot (0, 0)), prv::FxType::Filter); });
        mx.toggleDuckTrack (false, 6); mx.refresh(); pump (60);
        shot (*ed, pre + "_3_line_up_" + sz + ".png", 1.0f);
        return 0;
    }
    if (const char* pw17 = std::getenv ("GA_PW17"))
    {
        using V = PaulaProcessor::EditorState::View;
        const juce::String pre (pw17);
        const juce::String sz = juce::String (ed->getWidth()) + "x" + juce::String (ed->getHeight());
        auto& mx = ed->getMixer();
        proc->withLock ([&]
        {
            proc->song.numTracks = 16;
            auto& m = proc->song.mixer;
            m.group[0].name = "DRUMS"; m.group[2].name = "PADS";
            prv::mixroute::setTrackDest (m, 0, 1); prv::mixroute::setTrackDest (m, 1, 3);
            prv::initFxSlot (m.slot (prv::trackSlot (0, 0)), prv::FxType::Filter);
            prv::initFxSlot (m.slot (prv::groupSlot (0, 0)), prv::FxType::Compressor);
            prv::fxid::ensure (proc->song);
        });
        proc->updateMixerEffects();
        ed->setView (V::Mixer); ed->refreshAll(); pump (120);
        const bool keep = mx.fadersMode();
        const char* views[4] = { "1-8", "9-16", "all16", "groups" };
        for (int mode = 0; mode < 2; ++mode)
        {
            mx.setFadersMode (mode == 1); pump (30);
            for (int v = 0; v < 4; ++v)
            {
                if (v < 3) { mx.showGroupsView (false); mx.setStripView (v); } else mx.showGroupsView (true);
                mx.refresh(); play (20); mx.tick(); pump (60);
                shot (*ed, pre + "_" + (mode ? "faders" : "full") + "_" + views[v] + "_" + sz + ".png", 1.0f);
                const int strip = v == 3 ? prv::ui::MixerPage::kFirstGroupStrip : (v == 1 ? 8 : 0);
                const float px = prv::ui::Theme::px;
                std::printf ("MEASURE %s %s %s travel %.0f px (%.1f u) meter %.0f px (%.1f u) insert-row %d px (%.1f u) fader-area %d px; return %.0f, master %.0f\n",
                             sz.toRawUTF8(), mode ? "FADERS" : "FULL", views[v], mx.stripFaderTravel (strip), mx.stripFaderTravel (strip) / px, mx.stripMeterHeight (strip),
                             mx.stripMeterHeight (strip) / px, mx.stripRowHeight (strip), mx.stripRowHeight (strip) / px, mx.stripFaderBounds (strip).getHeight(),
                             mx.stripFaderTravel (16), mx.stripFaderTravel (18));
            }
        }
        mx.showGroupsView (false); mx.setFadersMode (keep);
        return 0;
    }
    if (const char* pw = std::getenv ("GA_PW"))
    {
        // (Production Workflow Programme, 20 Dec 2026) POLAR before / after for the first PW corrections - the same run on the base
        // (495575e, Mac feedback R3's code) and on pw/programme. Only public calls and keys found by their words, so it runs on both.
        //   item 2  (NEW-055): an instrument's FX page with a MORPH FILTER, then its EQ page (the owner's sequence)
        //   item 3  (PG-024): the instrument panel's keys with LOAD's, EDIT's and PARAMS's page up
        //   item 4  (PG-029): a stereo sample in the sample editor, whole and zoomed in
        // GA_PW=<file prefix>
        using V = PaulaProcessor::EditorState::View;
        const juce::String pre (pw);
        // (no window on a desktop here: isShowing() is false everywhere, so "shown" = it and its parents visible)
        auto shown = [] (juce::Component& c) { for (auto* p = &c; p->getParentComponent() != nullptr; p = p->getParentComponent()) if (! p->isVisible()) return false; return true; };
        auto findKey = [shown] (juce::Component& root, std::function<bool (const juce::String&)> wanted) -> prv::ui::PixButton*
        {
            std::function<prv::ui::PixButton* (juce::Component&)> walk = [&] (juce::Component& c) -> prv::ui::PixButton*
            {
                for (auto* ch : c.getChildren())
                {
                    if (auto* b = dynamic_cast<prv::ui::PixButton*> (ch)) if (shown (*b) && wanted (b->getButtonText().toUpperCase())) return b;
                    if (auto* f = walk (*ch)) return f;
                }
                return nullptr;
            };
            return walk (root);
        };
        auto click = [&] (juce::Component& root, std::function<bool (const juce::String&)> wanted, const char* what)
        {
            if (auto* b = findKey (root, wanted)) { if (b->onClick) b->onClick(); else b->triggerClick(); pump (150); return true; }
            std::printf ("PW: no key for %s\n", what);
            return false;
        };
        auto& mx = ed->getMixer();
        auto& ins = ed->getInstruments();
        st.instrument = 0;
        ed->setView (V::Pattern); ed->refreshAll(); pump (120);
        // item 2: FX page -> MORPH FILTER in slot 1 -> the EQ key
        proc->withLock ([&] { prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::Morph); });
        proc->updateMixerEffects();
        click (ins, [] (const juce::String& t) { return t == "FX"; }, "FX");
        mx.openEffect (prv::instrumentSlot (0, 0)); pump (200);
        shot (*ed, pre + "_item02_1_fx_morph.png", 1.0f);
        click (ins, [] (const juce::String& t) { return t == "EQ"; }, "EQ");
        pump (200);
        shot (*ed, pre + "_item02_2_eq_after_morph.png", 1.0f);
        if (! mx.getBounds().isEmpty()) shot (mx, pre + "_item02_2_eq_after_morph_page.png", 1.0f);
        proc->withLock ([&] { prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::None); });
        proc->updateMixerEffects();
        // items 44 / 53 / 56 (CP5): the main screen with FOLLOW beside LOOP, HOME beside MIXER and the clock left of CPU (3 s in)
        if (std::getenv ("GA_PW_TIMING") != nullptr)
        {
            // (D16 DIAGNOSTIC) the timing page while the song plays (a device's figures set as the app would)
            ed->setSize (1440, 940); ed->setView (V::Pattern); pump (100);
            proc->deviceReportedLatency.store (256); proc->deviceBuffer.store (512); proc->deviceOutLatency.store (768);
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            proc->withLock ([&] { proc->player.playSong (0, 0); });
            for (int k = 0; k < 150; ++k) { buf.clear(); proc->processBlock (buf, midi); }
            ed->openTiming(); pump (300);
            shot (*ed, pre + "_d16_timing_1440x940.png", 1.0f);
            // (CP12 review A) further down the page: the TRANSITIONS rows and PROCESSING (the arrow keys scroll it)
            for (int k = 0; k < 12; ++k) ed->getTiming().keyPressed (juce::KeyPress (juce::KeyPress::downKey));
            pump (100);
            shot (*ed, pre + "_d16_timing_scrolled_1440x940.png", 1.0f);
            if (std::getenv ("GA_PW_MODES") != nullptr)
            {
                // (CP11: mixer stages 6 / 11 and the D16 modes) a track through a group with an effect 1 ms late, track 1 with one 50 ms late (a
                // stand-in plug-in: the page shows what effects report); STUDIO, then PERFORMANCE with that one taken out
                struct LateFxGa : prv::Effect
                {
                    int lat; prv::DelayLine d; explicit LateFxGa (int l) : lat (l) { d.setMax (4096); }
                    void prepare (double) override {} void reset() override {}
                    void process (float* L, float* R, int n, const float*, double) override { d.process (L, R, n, lat); }
                    int latency() const override { return lat; }
                };
                ed->getTiming().close();
                proc->player.mixer().pluginFactory = [] (int, const prv::FxSlot& s, double) -> std::unique_ptr<prv::Effect> { return std::make_unique<LateFxGa> (s.pluginKey == "slow" ? 2400 : 48); };
                proc->withLock ([&]
                {
                    auto& m = proc->song.mixer;
                    auto& a = m.ch[0].inserts[5]; a.type = prv::FxType::Plugin; a.pluginKey = "slow"; a.pluginName = "LINEAR EQ";
                    prv::mixroute::setTrackDest (m, 1, 1); m.group[0].name = "DRUMS";
                    auto& b = m.group[0].inserts[0]; b.type = prv::FxType::Plugin; b.pluginKey = "fast"; b.pluginName = "BUS COMP";
                });
                proc->updateMixerEffects();
                for (int k = 0; k < 40; ++k) { buf.clear(); proc->processBlock (buf, midi); }
                ed->openTiming(); pump (300);
                shot (*ed, pre + "_d16_timing_studio_1440x940.png", 1.0f);
                ed->getTiming().close();
                ed->setLatencyMode (true, true);
                for (int k = 0; k < 40; ++k) { buf.clear(); proc->processBlock (buf, midi); }
                ed->openTiming(); pump (300);
                shot (*ed, pre + "_d16_timing_performance_1440x940.png", 1.0f);
                ed->setLatencyMode (false, false);
            }
            proc->withLock ([&] { proc->player.stop(); });
            return 0;
        }
        if (std::getenv ("GA_PW_GROUPS") != nullptr)
        {
            // (mixer stage 5) the mixer strips without the GROUPS key (as before) and with it; the GROUPS page with two tracks in DRUMS,
            // DRUMS in BUS (nested), one muted group, while the song plays - at two window sizes
            proc->withLock ([&]
            {
                auto& m = proc->song.mixer;
                prv::mixroute::setTrackDest (m, 0, 1); prv::mixroute::setTrackDest (m, 1, 1); prv::mixroute::setTrackDest (m, 2, 3);
                prv::mixroute::setGroupDest (m, 0, 2);
                m.group[0].name = "DRUMS"; m.group[0].volumeDb = -3.0f; m.group[0].send[0] = 0.3f;
                m.group[1].name = "BUS"; m.group[2].name = "BASS"; m.group[2].mute = true; m.group[2].pan = 90; m.group[1].send[1] = 0.2f; m.group[1].sendPre[1] = true;
                proc->song.trackNames[0] = "AMEN"; proc->song.trackNames[1] = "KICK"; proc->song.trackNames[2] = "REESE";
            });
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            proc->withLock ([&] { proc->player.playSong (0, 0); });
            for (auto dd : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 2560, 1440 } })
            {
                const juce::String size = juce::String (dd.x) + "x" + juce::String (dd.y);
                ed->setSize (dd.x, dd.y); ed->setView (V::Mixer); pump (100);
                auto onOpen = ed->getMixer().onOpenGroups;
                ed->getMixer().onOpenGroups = nullptr; ed->getMixer().opened(); ed->getMixer().resized(); pump (100);
                shot (*ed, pre + "_groups_0_mixer_without_key_" + size + ".png", 1.0f);
                ed->getMixer().onOpenGroups = onOpen; ed->getMixer().opened(); ed->getMixer().resized(); pump (100);
                shot (*ed, pre + "_groups_1_mixer_with_key_" + size + ".png", 1.0f);
                ed->openGroups(); pump (100);
                for (int k = 0; k < 40; ++k) { buf.clear(); proc->processBlock (buf, midi); }
                pump (200);
                shot (*ed, pre + "_groups_2_page_" + size + ".png", 1.0f);
                ed->getGroups().close(); pump (50);
            }
            proc->withLock ([&] { proc->player.stop(); });
            return 0;
        }
        if (std::getenv ("GA_PW_INS") != nullptr)
        {
            // (mixer stage 6) 8 inserts per mixer channel, 4 per instrument: the stage-5 scene (GA_PW_GROUPS) with effects in the new slots -
            // track 1 inserts 1, 2, 5, 8 (8 automated: A; 2 modulated: M), track 2 all 8, DRUMS (group 1) 1 and 6, return A 4, master 7,
            // instrument 01 insert 4 - while the song plays, at four window sizes: the strips folded and with "+n" open, the GROUPS page both
            // ways, a track's channel page and an instrument's FX page
            using T = prv::FxType;
            proc->withLock ([&]
            {
                auto& m = proc->song.mixer;
                prv::mixroute::setTrackDest (m, 0, 1); prv::mixroute::setTrackDest (m, 1, 1); prv::mixroute::setTrackDest (m, 2, 3);
                prv::mixroute::setGroupDest (m, 0, 2);
                m.group[0].name = "DRUMS"; m.group[0].volumeDb = -3.0f; m.group[0].send[0] = 0.3f;
                m.group[1].name = "BUS"; m.group[2].name = "BASS"; m.group[2].mute = true; m.group[2].pan = 90;
                proc->song.trackNames[0] = "AMEN"; proc->song.trackNames[1] = "KICK"; proc->song.trackNames[2] = "REESE";
                const T t1[] = { T::Compressor, T::Drive, T::None, T::None, T::Filter, T::None, T::None, T::Reverb };
                const T t2[] = { T::Filter, T::Drive, T::Compressor, T::Chorus, T::Phaser, T::Flanger, T::Delay, T::Space };
                for (int k = 0; k < prv::kChannelInserts; ++k) { prv::initFxSlot (m.ch[0].inserts[k], t1[k]); prv::initFxSlot (m.ch[1].inserts[k], t2[k]); }
                prv::initFxSlot (m.group[0].inserts[0], T::Compressor); prv::initFxSlot (m.group[0].inserts[5], T::Space);
                prv::initFxSlot (m.ret[0].inserts[3], T::Chorus); prv::initFxSlot (m.master.inserts[6], T::MultiTap);
                prv::initFxSlot (m.inst[0][3], T::Morph);
                prv::AutoLane l; l.target = prv::trackSlot (0, 7); l.param = 0; l.points = { { 0.0f, 0.4f, 0.0f }, { 1.0f, 0.8f, 0.0f } };
                proc->song.blocks[0].lanes.push_back (l);
                prv::initModulator (m.mods.mod[0], prv::ModSource::Lfo);
                m.mods.mod[0].route[0] = { prv::trackSlot (0, 1), 0, 0.3f, 0.5f, "AMEN DRIVE" };
            });
            proc->updateMixerEffects();
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            proc->withLock ([&] { proc->player.playSong (0, 0); });
            for (auto dd : { juce::Point<int> { 1280, 800 }, juce::Point<int> { 1440, 940 }, juce::Point<int> { 1920, 1200 }, juce::Point<int> { 2560, 1440 } })
            {
                const juce::String size = juce::String (dd.x) + "x" + juce::String (dd.y);
                ed->setSize (dd.x, dd.y); ed->setView (V::Mixer); ed->getMixer().opened(); ed->getMixer().resized(); pump (100);
                ed->getMixer().setInsertsOpen (false); ed->getMixer().refresh();
                for (int k = 0; k < 40; ++k) { buf.clear(); proc->processBlock (buf, midi); }
                pump (150);
                shot (*ed, pre + "_ins8_1_mixer_" + size + ".png", 1.0f);
                ed->getMixer().setInsertsOpen (true); pump (100);
                shot (*ed, pre + "_ins8_2_mixer_all8_" + size + ".png", 1.0f);
                ed->getMixer().setInsertsOpen (false); pump (50);
                ed->openGroups(); pump (100);
                ed->getGroups().showAllInserts (false);
                ed->getGroups().toggleSolo (0, false);   // (stage 9: DRUMS soloed - its tracks heard, the rest silent)
                for (int k = 0; k < 20; ++k) { buf.clear(); proc->processBlock (buf, midi); }
                pump (150);
                shot (*ed, pre + "_ins8_3_groups_" + size + ".png", 1.0f);
                ed->getGroups().toggleSolo (0, false);
                ed->getGroups().showAllInserts (true); pump (100);
                shot (*ed, pre + "_ins8_4_groups_all8_" + size + ".png", 1.0f);
                ed->getGroups().showAllInserts (false);
                ed->getGroups().close(); pump (50);
                ed->getMixer().openChannel (0); pump (150);
                shot (*ed, pre + "_ins8_5_channel_trk1_" + size + ".png", 1.0f);
                ed->getMixer().openEffect (prv::instrumentSlot (0, 3)); pump (150);
                shot (*ed, pre + "_ins8_6_instrument_fx4_" + size + ".png", 1.0f);
                ed->setView (V::Pattern); pump (50);
            }
            proc->withLock ([&] { proc->player.stop(); });
            return 0;
        }
        if (std::getenv ("GA_PW_51") != nullptr)
        {
            // (item 51) 16 CH with long names of their own: track 3 (selected) scrolling, the others cut
            proc->withLock ([&]
            {
                auto& sg = proc->song; sg.numTracks = 16;
                const char* nm[] = { "AMEN BREAK", "REESE BASS", "REESE BASSLINE DELUXE", "STABS", "", "AMBIENT PADS FOREVER", "", "KICK", "", "", "", "VOCAL CHOPS HIGH" };
                for (int k = 0; k < 12; ++k) sg.trackNames[(size_t) k] = nm[k];
            });
            for (auto dd : { juce::Point<int> { 2560, 1440 }, juce::Point<int> { 1440, 940 } })
            {
                ed->setSize (dd.x, dd.y); ed->setView (V::Pattern); proc->editorState.track = 2;
                ed->getPattern().setAllTracks (prv::ui::PatternEditor::kAll16Ch); ed->refreshAll(); ed->resized();
                pump (2600);   // (into the scroll)
                shot (*ed, pre + "_item51_16ch_" + juce::String (dd.x) + "x" + juce::String (dd.y) + ".png", 1.0f);
            }
            return 0;
        }
        if (std::getenv ("GA_PW_NAMES") != nullptr)
        {
            // (items 46 / 11) NOTES beside EDIT on the main view (1440 and 2056); the mixer showing the tracks' own names (1440)
            for (auto dd : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 2056, 1224 } })
            {
                ed->setSize (dd.x, dd.y); ed->setView (V::Pattern); pump (150);
                shot (*ed, pre + "_item46_" + juce::String (dd.x) + "x" + juce::String (dd.y) + ".png", 1.0f);
            }
            {
                // (item 37) EDIT on, track 3 being recorded: the red outline (steady for the picture)
                const bool flashWas = prv::ui::PatternEditor::recordFlash();
                prv::ui::PatternEditor::setRecordFlash (false);
                ed->setSize (1440, 940); proc->editorState.track = 2; proc->editorState.editMode = true; ed->refreshAll(); pump (150);
                shot (*ed, pre + "_item37_recording_1440x940.png", 1.0f);
                proc->editorState.editMode = false; ed->refreshAll(); pump (20);
                prv::ui::PatternEditor::setRecordFlash (flashWas);
            }
            ed->setSize (1440, 940);
            proc->withLock ([&] { proc->song.trackNames[0] = "AMEN"; proc->song.trackNames[1] = "REESE"; proc->song.trackNames[3] = "STABS"; });
            ed->setView (V::Mixer); ed->refreshAll(); pump (200);
            shot (*ed, pre + "_item11_mixer_names_1440x940.png", 1.0f);
            // (item 14) track 1's EQ with a bell at 1 kHz, the mouse over 2.5 kHz while the song plays (the spectrum shows)
            proc->withLock ([&] { auto& b = proc->song.mixer.ch[0].eq.band[0]; b.used = b.on = true; b.type = prv::EqType::Bell; b.freq = 1000.0f; b.gain = 6.0f; b.q = 1.0f; });
            auto& mxp = ed->getMixer();
            mxp.openChannel (0); pump (100);
            juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
            proc->withLock ([&] { proc->player.playSong (0, 0); });
            for (int k = 0; k < 200; ++k) { buf.clear(); proc->processBlock (buf, midi); if ((k & 7) == 0) pump (5); }
            auto& eg = mxp.eqGraphView();
            const juce::Point<float> at { eg.hzToX (2500.0), eg.dbToY (-8.0) };
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            eg.mouseMove (juce::MouseEvent (src, at, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &eg, &eg, juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 0, false));
            pump (50);
            shot (*ed, pre + "_item14_eq_hover_1440x940.png", 1.0f);
            proc->withLock ([&] { proc->player.stop(); });
            return 0;
        }
        if (std::getenv ("GA_PW_ACT") != nullptr)
        {
            // (items 22 + 54, POLAR proof) instrument 01 selected while the song plays: its tracks outlined, each instrument's tracks,
            // lamps and rings; then 16 tracks with 01 also on track 12: the bank 9-16 outlined
            for (auto dd : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 2056, 1224 } })
            {
                ed->setSize (dd.x, dd.y); ed->setView (V::Pattern); proc->editorState.instrument = 0; ed->refreshAll(); pump (150);
                juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
                proc->withLock ([&] { proc->player.playSong (0, 0); });
                for (int k = 0; k < 300; ++k) { buf.clear(); proc->processBlock (buf, midi); }
                pump (200);
                shot (*ed, pre + "_items22_54_" + juce::String (dd.x) + "x" + juce::String (dd.y) + ".png", 1.0f);
                proc->withLock ([&] { proc->player.stop(); });
            }
            ed->setSize (1440, 940);
            proc->withLock ([&] { proc->song.numTracks = 16; proc->song.blocks[0].at (0, 11) = prv::Cell { 25, 1, 0, 0 }; });
            proc->editorState.track = 2; ed->refreshAll(); ed->resized(); pump (200);
            shot (*ed, pre + "_items22_54_banks_1440x940.png", 1.0f);
            return 0;
        }
        if (std::getenv ("GA_PW_TOP") != nullptr)
        {
            for (auto dd : { juce::Point<int> { 1440, 940 }, juce::Point<int> { 2056, 1224 } })
            {
                ed->setSize (dd.x, dd.y); ed->setView (V::Pattern); pump (150);
                juce::AudioBuffer<float> buf (2, 480); juce::MidiBuffer midi;
                proc->withLock ([&] { proc->player.playSong (0, 0); });
                for (int k = 0; k < 300; ++k) { buf.clear(); proc->processBlock (buf, midi); }
                pump (200);   // (the editor's timer draws the clock)
                shot (*ed, pre + "_items44_53_56_" + juce::String (dd.x) + "x" + juce::String (dd.y) + ".png", 1.0f);
                proc->withLock ([&] { proc->player.stop(); });
            }
            return 0;
        }
        // item 1 (PG-028, D1): built-in effects from 3 to 12 controls, D4-B's fixed 12 units (before) and D1's adaptive sizes
        // (after), at three window sizes. GA_PW_FIXED=1 draws the "before" with the same build
        {
            const bool fixed = std::getenv ("GA_PW_FIXED") != nullptr;
            prv::ui::MixerPage::fxDialFixed = fixed;
            const prv::FxType kinds[] = { prv::FxType::Dimension, prv::FxType::Filter, prv::FxType::Compressor, prv::FxType::PhatCrusher,
                                          prv::FxType::Morph, prv::FxType::Vast };
            const int dims[][2] = { { 1024, 700 }, { 1440, 940 }, { 1728, 1117 }, { 2056, 1224 }, { 2560, 1440 } };   // (1728 x 1117: a 16-inch MacBook Pro's default; 2056 x 1224: the owner's window in the PDF)
            for (auto& dd : dims)
            {
                ed->setSize (dd[0], dd[1]); pump (150);
                const juce::String sz = juce::String (dd[0]) + "x" + juce::String (dd[1]);
                for (auto t : kinds)
                {
                    proc->withLock ([&] { prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (0, 0)), t); });
                    proc->updateMixerEffects();
                    ed->setView (V::Pattern); pump (40);
                    click (ins, [] (const juce::String& tt) { return tt == "FX"; }, "FX");
                    mx.openEffect (prv::instrumentSlot (0, 0)); pump (200);
                    juce::String nm (prv::fxName (t)); nm = nm.replaceCharacter (' ', '_');
                    std::fprintf (stderr, "PW item 1 %s %s: dial %.1f units\n", nm.toRawUTF8(), sz.toRawUTF8(), mx.fxDialNow);
                    if (std::getenv ("GA_PW_MODS") == nullptr) { shot (*ed, pre + "_item01_" + nm + "_" + sz + ".png", 1.0f); continue; }
                    // (CP1 review: the modulation section's graphs and knobs adapt too) the effect with an LFO 1, then an ENV 1 as well
                    auto& dp = mx.deviceModPanel();
                    const auto targets = prv::deviceTargets (t);
                    if (targets.empty() || ! dp.isVisible()) continue;
                    for (auto tab : { prv::DeviceTab::Lfo1, prv::DeviceTab::Env1 })
                    {
                        dp.selectTab (tab); pump (20);
                        dp.addModulator (targets[0]); pump (120);
                        juce::String tn (prv::deviceTabName (tab)); tn = tn.removeCharacters (" ");
                        std::fprintf (stderr, "PW item 1 %s %s %s: effect dial %.1f, modulation dial %.1f, %s, section %s\n", nm.toRawUTF8(), sz.toRawUTF8(), tn.toRawUTF8(),
                                      mx.fxDialNow, dp.dialNow(), dp.roomless() ? "no room" : dp.graphAbove() ? "graph over" : dp.graph().isVisible() ? "graph beside" : "no graph",
                                      (dp.getBounds().toString() + " | mixer " + mx.getBounds().toString() + " | " + mx.fxLayoutTier).toRawUTF8());
                        shot (*ed, pre + "_item01mod_" + nm + "_" + tn + "_" + sz + ".png", 1.0f);
                        if (std::getenv ("GA_PW_EXPAND") != nullptr && ! dp.fullyShown())
                        {
                            // (item 1, owner option B: EXPAND - the section on the whole FX page; the effect's knobs back with its key)
                            dp.moreKey().onClick(); pump (60);
                            shot (*ed, pre + "_item01expand_" + nm + "_" + tn + "_" + sz + ".png", 1.0f);
                            mx.fxBackKey().onClick(); pump (30);
                        }
                    }
                    for (auto tab : { prv::DeviceTab::Env1, prv::DeviceTab::Lfo1 }) { dp.selectTab (tab); dp.removeModulator(); }
                    pump (40);
                }
            }
            prv::ui::MixerPage::fxDialFixed = false;
            proc->withLock ([&] { prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (0, 0)), prv::FxType::None); });
            proc->updateMixerEffects();
            ed->setSize (1440, 940); pump (150);
            if (std::getenv ("GA_PW_ITEM1_ONLY") != nullptr) return 0;
        }
        // item 3: the keys with each instrument page up (EQ / FX for comparison)
        const std::pair<const char*, const char*> keys[] = { { "LOAD", "load" }, { "EDIT", "edit" }, { "PARAMS", "params" }, { "EQ", "eq" }, { "FX", "fx" } };
        for (auto& k : keys)
        {
            ed->setView (V::Pattern); pump (80);
            const juce::String want (k.first);
            click (ins, [want] (const juce::String& t) { return t == want; }, k.first);
            ed->refreshAll(); pump (250);
            std::fprintf (stderr, "PW item 3 %s: panel %s, showing %d\n", k.first, ins.getBounds().toString().toRawUTF8(), (int) ins.isShowing());
            if (! ins.getBounds().isEmpty()) shot (ins, pre + "_item03_keys_" + juce::String (k.second) + ".png", 2.0f);
            shot (*ed, pre + "_item03_window_" + juce::String (k.second) + ".png", 1.0f);
        }
        // item 4: a stereo sample (the right channel the left one, later and quieter), whole and zoomed in
        proc->withLock ([&]
        {
            auto& a = proc->song.instruments[0];
            a.dataR.assign (a.data.size(), 0);
            for (size_t i = 0; i < a.data.size(); ++i) a.dataR[i] = (int16_t) (a.data[(i + 700) % a.data.size()] / 2);
        });
        ed->setView (V::SampleEdit); ed->refreshAll(); pump (250);
        shot (*ed, pre + "_item04_1_stereo_whole.png", 1.0f);
        auto& se = ed->getSampleEditor();
        for (int z = 0; z < 7; ++z) if (! click (se, [] (const juce::String& t) { return t == "ZOOM +"; }, "ZOOM +")) break;
        pump (150);
        shot (*ed, pre + "_item04_2_stereo_zoomed.png", 1.0f);
        for (int z = 0; z < 5; ++z) if (! click (se, [] (const juce::String& t) { return t == "ZOOM +"; }, "ZOOM +")) break;
        pump (150);
        shot (*ed, pre + "_item04_3_stereo_samples.png", 1.0f);
        proc->withLock ([&] { proc->song.instruments[0].dataR.clear(); });
        ed->setView (V::Pattern); pump (60);
        // items 31 / 52: the main window's command row with AUTO INST (off) beside NOTE-OFFS
        ed->resized(); pump (120);
        shot (*ed, pre + "_item31_main.png", 1.0f);
        return 0;
    }
    if (const char* tb6 = std::getenv ("GA_TB6FX"))
    {
        // (Test Build 6, WP4 / PG-027) the built-in FX page with effects of 3 to 12 controls, at two sizes: the same run on the
        // code before and after gives the before / after pairs. GA_TB6FX=<file prefix>
        const juce::String pre (tb6);
        // GA_FXDIAL=<units>: the knobs at another dial size (Test Build 6, D4: the POLAR synth dial 19 or the brief's 36 px = 12)
        if (const char* dial = std::getenv ("GA_FXDIAL")) prv::ui::MixerPage::fxDialUnits = (float) std::atof (dial);
        const prv::FxType types[] = { prv::FxType::Dimension, prv::FxType::Filter, prv::FxType::Drive, prv::FxType::Delay,
                                      prv::FxType::Flanger, prv::FxType::PhatCrusher, prv::FxType::DubDelay, prv::FxType::Vast, prv::FxType::Tremolo };
        const int dims[][2] = { { 1440, 940 }, { 1280, 800 } };
        for (auto& d : dims)
            for (auto t : types)
            {
                proc->withLock ([&] { prv::initFxSlot (proc->song.mixer.slot (prv::instrumentSlot (0, 0)), t); });
                proc->updateMixerEffects();
                ed->setSize (d[0], d[1]); pump (200);
                st.instrument = 0; ed->refreshAll();
                ed->getInstruments().openEqFx(); pump (100);
                ed->getMixer().openEffect (prv::instrumentSlot (0, 0)); pump (200);
                const auto n = juce::String (prv::fxName (t)).removeCharacters (" -&").toLowerCase();
                shot (*ed, pre + "_" + n + "_" + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png", 1.0f);
            }
        // (Test Build 6, D7) TREMOLO with its GATE on (LOOP): the same device, its GATE controls set (after only)
        ed->setSize (1440, 940); pump (200);
        proc->withLock ([&] {
            auto& sl = proc->song.mixer.slot (prv::instrumentSlot (0, 0));
            prv::initFxSlot (sl, prv::FxType::Tremolo);
            sl.p[prv::kGateMode] = 1.0f / 3.0f; sl.p[2] = 1.0f; sl.p[1] = 1.0f / 11.0f; sl.p[3] = 1.0f;
            proc->song.mixer.gateOn = true;
        });
        proc->updateMixerEffects();
        st.instrument = 0; ed->refreshAll();
        ed->getInstruments().openEqFx(); pump (100);
        ed->getMixer().openEffect (prv::instrumentSlot (0, 0)); pump (200);
        shot (*ed, pre + "_tremolo_gate_loop_1440x940.png", 1.0f);
        // (WP1) a TABLE row's command picked with the pattern's EFFECT COMMANDS window
        ed->setSize (1440, 940); pump (200);
        proc->withLock ([&]
        {
            auto& t = proc->song.instruments[0].table;
            t.on = true; t.speed = 1;
            t.rows[0].cmd = 0xE; t.rows[0].param = 0x90;
            t.rows[1].note = 12; t.rows[1].cmd = prv::cmdLetter ('L'); t.rows[1].param = 0x60;
            t.rows[2].cmd = prv::kCmdHop; t.rows[2].param = 0x00;
        });
        st.instrument = 0; ed->refreshAll();
        ed->setView (PaulaProcessor::EditorState::View::Table); pump (200);
        ed->getTablePage().showFxMenu (1, 0); pump (200);
        shot (*ed, pre + "_table_command_window_1440x940.png", 1.0f);
        return 0;
    }
    if (const char* wp7 = std::getenv ("GA_WP7FX"))
    {
        // (Test Build 6, WP7) the effects that gained controls - COMPRESSOR (DETECT, KNEE, SC FILTER and its gain reduction meter),
        // CHORUS / FLANGER / PHASER (SYNC), FREQ SHIFTER (CARRIER) - on a track insert, at two sizes; the same run on the code
        // before and after gives the before / after pairs. GA_WP7FX=<file prefix>
        const juce::String pre (wp7);
        struct Case { prv::FxType t; const char* name; std::vector<std::pair<int, float>> set; };
        const Case cases[] = { { prv::FxType::Compressor, "compressor", { { 6, 1.0f }, { 7, 0.5f }, { 8, 0.4f } } },
                               { prv::FxType::Chorus, "chorus", { { 5, 1.0f } } },
                               { prv::FxType::Flanger, "flanger", { { 7, 1.0f } } },
                               { prv::FxType::Phaser, "phaser", { { 7, 1.0f } } },
                               { prv::FxType::FreqShift, "ring", { { 0, 1.0f }, { 6, 1.0f } } } };
        const int dims[][2] = { { 1440, 940 }, { 1280, 800 } };
        for (auto& d : dims)
            for (const auto& c : cases)
            {
                proc->withLock ([&] {
                    auto& sl = proc->song.mixer.slot (prv::trackSlot (0, 0));
                    prv::initFxSlot (sl, c.t);
                    for (const auto& kv : c.set) sl.p[kv.first] = kv.second;
                });
                proc->updateMixerEffects();
                ed->setSize (d[0], d[1]); pump (200);
                ed->refreshAll();
                ed->setView (PaulaProcessor::EditorState::View::Mixer); pump (200);
                ed->getMixer().openEffect (prv::trackSlot (0, 0)); pump (200);
                if (c.t == prv::FxType::Compressor)   // (after only: a gain reduction of 9 dB as the audio thread would leave it)
                    for (int i = 0; i < 3; ++i) { proc->player.mixer().uiFxGr[prv::trackSlot (0, 0)].store (-9.0f); ed->getMixer().tick(); pump (60); }
                shot (*ed, pre + "_" + c.name + "_" + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png", 1.0f);
            }
        return 0;
    }
    if (const char* tb6m = std::getenv ("GA_TB6MOD"))
    {
        // (Test Build 6, D8) the MODULATION page with modulators 1 and 16 in use (and, when the build holds more than 16, 17
        // and the last), at two sizes, then modulator 1 and the last selected: the same run on the code before and after gives
        // the before / after pairs. GA_TB6MOD=<file prefix>
        const juce::String pre (tb6m);
        proc->withLock ([&]
        {
            auto& mods = proc->song.mixer.mods;
            const int used[] = { 0, 15, 16, prv::kMods - 1 };
            for (int i : used)
            {
                if (i >= prv::kMods) continue;
                auto& md = mods.mod[i];
                md.source = (i % 2 == 0) ? prv::ModSource::Lfo : prv::ModSource::Stepper;
                md.route[0].target = prv::instrumentSlot (0, 0); md.route[0].param = 0; md.route[0].amount = 0.5f;
            }
        });
        proc->updateMixerEffects();
        ed->setView (PaulaProcessor::EditorState::View::Mixer); pump (200);
        const int dims[][2] = { { 1440, 940 }, { 1280, 800 } };
        for (auto& d : dims)
            for (int sel : { 0, prv::kMods - 1 })
            {
                ed->setSize (d[0], d[1]); pump (200);
                ed->getMixer().showMods (sel); pump (300);
                shot (*ed, pre + "_modulation_mod" + juce::String (sel + 1) + "_" + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png", 1.0f);
            }
        // (Test Build 6, WP8; after only) a FILTER's modulation section on each kind of tab, and a TREMOLO's GATE steps
        const int slot = prv::instrumentSlot (0, 0);
        proc->withLock ([&] { auto& mods = proc->song.mixer.mods; for (int i = 0; i < prv::kMods; ++i) mods.mod[i] = prv::Modulator {}; prv::initFxSlot (proc->song.mixer.slot (slot), prv::FxType::Filter); });
        proc->updateMixerEffects();
        for (auto& d : dims)
        {
            ed->setSize (d[0], d[1]); pump (200);
            st.instrument = 0; ed->refreshAll();
            ed->getInstruments().openEqFx(); pump (100);
            ed->getMixer().openEffect (slot); pump (200);
            auto& dp = ed->getMixer().deviceModPanel();
            const juce::String dim = "_" + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png";
            dp.selectTab (prv::DeviceTab::Lfo1); pump (100);
            shot (*ed, pre + "_device_empty" + dim, 1.0f);
            const auto targets = prv::deviceTargets (prv::FxType::Filter);
            const int cutoff = targets.size() > 1 ? targets[1] : targets[0];   // (FILTER: MODE, CUTOFF, ...)
            if (dp.modulator() < 0) dp.addModulator (cutoff);
            dp.setExt ("DRAWN WAVE", [] (prv::ModExt& x) { x.drawn = true; prv::modDefaultShape (x, prv::ModSource::Lfo); });
            pump (150); shot (*ed, pre + "_device_lfo_drawn" + dim, 1.0f);
            dp.selectTab (prv::DeviceTab::Env1); pump (100);
            if (dp.modulator() < 0) dp.addModulator (cutoff);
            pump (150); shot (*ed, pre + "_device_env_adsr" + dim, 1.0f);
            dp.setEnvType (true); pump (150); shot (*ed, pre + "_device_env_mseg" + dim, 1.0f);
            dp.selectTab (prv::DeviceTab::Step); pump (100);
            if (dp.modulator() < 0) dp.addModulator (targets.size() > 2 ? targets[2] : cutoff);
            pump (150); shot (*ed, pre + "_device_step" + dim, 1.0f);
        }
        proc->withLock ([&] { auto& t = proc->song.mixer.slot (slot); prv::initFxSlot (t, prv::FxType::Tremolo); t.p[prv::kGateMode] = 1.0f / 3.0f; proc->song.mixer.gateOn = true; });
        proc->updateMixerEffects();
        for (auto& d : dims)
        {
            ed->setSize (d[0], d[1]); pump (200);
            st.instrument = 0; ed->refreshAll();
            ed->getInstruments().openEqFx(); pump (100);
            ed->getMixer().openEffect (slot); pump (250);
            ed->getMixer().deviceModPanel().selectGateTab(); pump (150);
            shot (*ed, pre + "_device_tremolo_gate_steps_" + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png", 1.0f);
        }
        return 0;
    }
    if (const char* pg = std::getenv ("GA_PG021"))
    {
        // (PG-021, checkpoint 9) an instrument's EQ and FX pages beside EDIT and PARAMS, at the usual size, the minimum and two
        // full-screen sizes. GA_PG021=<file prefix>: the same run on the code before and after gives the before / after pairs.
        using V = PaulaProcessor::EditorState::View;
        const juce::String pre (pg);
        proc->withLock ([&]
        {
            auto& m = proc->song.mixer;
            prv::initFxSlot (m.slot (prv::instrumentSlot (0, 0)), prv::FxType::Delay);
            prv::initFxSlot (m.slot (prv::instrumentSlot (0, 1)), prv::FxType::Reverb);
            auto& b = proc->song.instruments[0].eq.band[0];
            b.used = b.on = true; b.type = prv::EqType::Bell; b.freq = 2400.0f; b.gain = 4.5f; b.q = 1.2f;
        });
        proc->updateMixerEffects();
        const int dims[][2] = { { 1440, 940 }, { 1280, 800 }, { 1920, 1080 }, { 2560, 1440 } };
        for (auto& d : dims)
        {
            ed->setSize (d[0], d[1]); pump (200);
            const juce::String sz = "_" + juce::String (d[0]) + "x" + juce::String (d[1]) + ".png";
            st.instrument = 0; ed->refreshAll();
            auto& ip = ed->getInstruments();
            ip.openSampleEditor(); pump (200); shot (*ed, pre + "_edit" + sz, 1.0f);
            ip.openParams(); pump (200);       shot (*ed, pre + "_params" + sz, 1.0f);
            ip.openEqFx(); pump (200); play (20); shot (*ed, pre + "_eq" + sz, 1.0f);   // (the EQ/FX key)
            ed->getMixer().openEffect (prv::instrumentSlot (0, 0)); pump (200); shot (*ed, pre + "_fx" + sz, 1.0f);   // (its first insert)
            ed->setView (V::Mixer); pump (200); shot (*ed, pre + "_mixer" + sz, 1.0f);   // (the MIXER itself, for comparison)
            ed->setView (V::Pattern); pump (100);
        }
        return 0;
    }
    shot (*ed, "01_main.png");
    if (std::getenv ("GA_POLAR") != nullptr)
    {
        // (POLAR Design A, revision 2) before / after at the same size: GA_POLAR=before keeps the checkpoint 3 layout.
        // Prints what the pattern measures in each state, from the layout itself (window pixels, not screen pixels).
        using F = PaulaProcessor::FocusSection;
        using V = PaulaProcessor::EditorState::View;
        const bool before = juce::String (std::getenv ("GA_POLAR")) == "before";
        PaulaEditor::polarR2Enabled = ! before;
        proc->withLock ([&] { proc->song.sections = { { 0, "INTRO" }, { 2, "VERSE" }, { 4, "DROP" } }; });
        auto measure = [&] (const char* what)
        {
            const auto pb = ed->patternBoundsForTest();
            const float rh = ed->patternRowHeightForTest(), area = ed->patternRowsAreaForTest();
            std::printf ("MEASURE %s %s window %dx%d pattern_h %d rows_area %.1f row_h %.2f rows %.2f\n", before ? "before" : "after", what, ed->getWidth(), ed->getHeight(),
                         pb.getHeight(), (double) area, (double) rh, (double) (area / std::max (1.0f, rh)));
        };
        auto state = [&] (int tracks, bool big, bool spectrum, int view, bool lane)
        {
            proc->withLock ([&] { proc->song.numTracks = tracks; });
            st.fourTrackView = big; st.showSpectrum = spectrum; st.blockView = view; st.track = tracks > 8 ? (big ? 13 : 9) : 1; st.line = 19; st.view = V::Pattern;
            ed->setLane (lane); ed->setFocusSection (F::Page); ed->refreshAll(); ed->resized(); ed->repaint(); pump (120);
        };
        state (8, false, true, 0, false);   measure ("normal_8_tracks_scroll_spectrum");     shot (*ed, "p01_normal_8.png");
        state (16, false, true, 0, false);  measure ("normal_16_tracks_scroll_spectrum");    shot (*ed, "p02_normal_16_banks.png");
        state (16, true, true, 0, false);   measure ("bigview_16_tracks_scroll_spectrum");   shot (*ed, "p03_bigview_16_banks.png");
        state (16, true, false, 0, false);  measure ("bigview_16_tracks_scroll_no_spectrum"); shot (*ed, "p04_bigview_16_no_spectrum.png");
        state (16, false, true, 0, true);   measure ("normal_16_tracks_arranger");           shot (*ed, "p05_arranger_16.png");
        for (int d : { 1, 2, 4, 8 })
        {
            state (16, false, true, d, false);
            measure ((juce::String ("normal_16_tracks_view_") + (d == 1 ? "full" : d == 2 ? "half" : d == 4 ? "quarter" : "eighth")).toRawUTF8());
            shot (*ed, ("p06_view_" + std::to_string (d) + ".png").c_str());
        }
        state (12, true, true, 0, false);   measure ("bigview_12_tracks_scroll_spectrum");   shot (*ed, "p07_bigview_12_three_banks.png");
        state (16, false, true, 0, false);
        if (! before)
        {
            // the grouped menu: its entries drawn by the app's own menu drawing (the look-and-feel's item painter), top level
            // and each submenu side by side. A pop-up window cannot open without a screen, so this is the list, not the window.
            std::fflush (stdout);
            {
                auto& lf = juce::LookAndFeel::getDefaultLookAndFeel();
                auto render = [&] (const juce::PopupMenu& menu, const juce::String& title) -> juce::Image
                {
                    struct Row { juce::PopupMenu::Item item; int w, h; };
                    std::vector<Row> rows; int W = 200, H = 0;
                    for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                    {
                        const auto& i = it.getItem(); int w = 0, h = 0;
                        lf.getIdealPopupMenuItemSize (i.text, i.isSeparator, 24, w, h);
                        if (i.isSectionHeader) h += 6;
                        rows.push_back ({ i, w, h }); W = std::max (W, w + 90); H += h;
                        std::printf ("MENU %s | %s%s%s%s%s\n", title.toRawUTF8(), i.isSeparator ? "----" : i.text.toRawUTF8(), i.isSectionHeader ? "  [heading]" : "",
                                     i.isSeparator || i.isSectionHeader || i.isEnabled ? "" : "  [not available]", i.isTicked ? "  [ticked]" : "", i.subMenu != nullptr ? "  [submenu]" : "");
                    }
                    juce::Image img (juce::Image::RGB, W * 2, std::max (2, H * 2 + 16), true);
                    juce::Graphics g (img); g.addTransform (juce::AffineTransform::scale (2.0f));
                    lf.drawPopupMenuBackground (g, W, H + 8);
                    int y = 4;
                    for (auto& r : rows)
                    {
                        const juce::Rectangle<int> area (0, y, W, r.h);
                        if (r.item.isSectionHeader) lf.drawPopupMenuSectionHeader (g, area, r.item.text);
                        else lf.drawPopupMenuItem (g, area, r.item.isSeparator, r.item.isEnabled, false, r.item.isTicked, r.item.subMenu != nullptr, r.item.text, r.item.shortcutKeyDescription, nullptr, nullptr);
                        y += r.h;
                    }
                    return img;
                };
                const auto menu = ed->buildAppMenu();
                std::vector<juce::Image> parts { render (menu, "MAIN") };
                for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
                    if (it.getItem().subMenu != nullptr && ! it.getItem().text.startsWith ("Skin")) parts.push_back (render (*it.getItem().subMenu, it.getItem().text.upToFirstOccurrenceOf ("   ", false, false)));
                int W = 0, H = 0; for (auto& im : parts) { W += im.getWidth() + 24; H = std::max (H, im.getHeight()); }
                juce::Image all (juce::Image::RGB, W, H, true); juce::Graphics g (all); g.fillAll (juce::Colour (0xffe8e8e8));
                int x = 0; for (auto& im : parts) { g.drawImageAt (im, x, 0); x += im.getWidth() + 24; }
                auto f = outDir.getChildFile ("p08_menu.png"); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (all, os);
                // AUDIO's list the same way, and the AUDIO key under it as the window draws it
                const auto list = render (ed->buildAudioModelMenu(), "AUDIO");
                const auto keyImg = ed->createComponentSnapshot (ed->audioKeyBoundsForTest().expanded (6), true, 2.0f);
                juce::Image both (juce::Image::RGB, std::max (list.getWidth(), keyImg.getWidth()), list.getHeight() + keyImg.getHeight() + 12, true);
                { juce::Graphics g2 (both); g2.fillAll (juce::Colour (0xffe8e8e8)); g2.drawImageAt (keyImg, 0, 0); g2.drawImageAt (list, 0, keyImg.getHeight() + 12); }
                auto f2 = outDir.getChildFile ("p09_audio_dropdown.png"); f2.deleteFile(); juce::FileOutputStream os2 (f2); juce::PNGImageFormat().writeImageToStream (both, os2);
                // (PG-020) the same list under S950: the options that model fixes, greyed (STEPPED on, 8-BIT / 8CH GRIT / LED off)
                ed->audioMenuChosen (4); pump (60); ed->refreshAll(); pump (20);
                const auto akai = render (ed->buildAudioModelMenu(), "AUDIO_S950");
                auto f3 = outDir.getChildFile ("p14_audio_dropdown_s950.png"); f3.deleteFile(); juce::FileOutputStream os3 (f3); juce::PNGImageFormat().writeImageToStream (akai, os3);
                ed->audioMenuChosen (1); pump (60); ed->refreshAll(); pump (20);
            }
            ed->setMasterPercent (40); pump (50); shot (*ed, "p10_monitor_40.png");   // (PW.4 C04: MONITOR, 0 .. 100 %)
            ed->setMasterPercent (100);
            const bool was = ed->autosaveOn(); ed->setAutosaveOn (false); pump (50); shot (*ed, "p11_autosave_off.png"); ed->setAutosaveOn (was);
            // (PG-019) track names in the header: short, long (16 letters, the most a name takes), none (TRACK n), one muted;
            // the normal view and BIG VIEW
            proc->withLock ([&]
            {
                const char* names[] = { "AMEN", "LONG BASS RESAMP", "", "PAD WIDE STRINGS", "HATS", "", "VOX CHOP", "FX RISER" };
                for (int t = 0; t < 8; ++t) proc->song.trackNames[(size_t) t] = names[t];
            });
            proc->player.mute[4] = true;
            state (8, false, true, 0, false); shot (*ed, "p12_track_names.png");
            state (8, true, true, 0, false);  shot (*ed, "p13_track_names_bigview.png");
            proc->player.mute[4] = false;
            // (checkpoint 11; Test Build 3 independent review: native EQ and FX screenshots in the next scheduled native build)
            // PG-021, an instrument's EQ and FX pages in the window, made by the run the native GUI step already makes. Last in
            // the run, so that nothing here can cost another shot. The same set-up as GA_PG021's
            proc->withLock ([&]
            {
                auto& m = proc->song.mixer;
                prv::initFxSlot (m.slot (prv::instrumentSlot (0, 0)), prv::FxType::Delay);
                prv::initFxSlot (m.slot (prv::instrumentSlot (0, 1)), prv::FxType::Reverb);
                auto& b = proc->song.instruments[0].eq.band[0];
                b.used = b.on = true; b.type = prv::EqType::Bell; b.freq = 2400.0f; b.gain = 4.5f; b.q = 1.2f;
            });
            proc->updateMixerEffects();
            st.instrument = 0; ed->setView (PaulaProcessor::EditorState::View::Pattern); ed->refreshAll(); pump (100);
            auto& ip = ed->getInstruments();
            ip.openEqFx(); pump (200); play (20); shot (*ed, "p15_pg021_eq.png");
            ed->getMixer().openEffect (prv::instrumentSlot (0, 0)); pump (200); shot (*ed, "p16_pg021_fx.png");
            ed->setView (PaulaProcessor::EditorState::View::Pattern); pump (100);
        }
        return 0;
    }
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
