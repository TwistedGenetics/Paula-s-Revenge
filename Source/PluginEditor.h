// Paula's Revenge - main window
#pragma once
struct Ui2Test;   // (the UI-2 acceptance tests: tools/gui_audit/ui2_test.cpp)

#include <JuceHeader.h>
#include "engine/SongOps.h"
#include <mutex>
#include <optional>
#include <thread>
#include "PluginProcessor.h"
#include "ui/LogoMark.h"
#include "ui/PolarMenu.h"
#include "ui/TilePage.h"
#include "ui/AutomationPanel.h"
#include "ui/BankDock.h"   // (MOD-V4 B)
#include "ui/ModMatrix.h"
#include "ui/PolarNav.h"
#include "ui/LoadPanel.h"
#include "ui/BouncePanel.h"
#include "ui/DrumLabPage.h"
#include "ui/RangeExportPanel.h"
#include "ui/RenderJob.h"
#include "ui/Widgets.h"
#include "Autosave.h"
#include "ui/PatternEditor.h"
#include "ui/Panels.h"
#include "ui/LanePads.h"
#include "ui/Spectrum.h"
#include "ui/SampleEditor.h"
#include "ui/SampleBrowser.h"
#include "ui/ParamsPage.h"
#include "ui/SynthPage.h"
#include "ui/EnginePage.h"
#include "ui/Tooltips.h"
#include "ui/MidiOutPage.h"
#include "ui/ChoiceBox.h"
#include "ui/HelpPage.h"
#include "ui/ChordsPage.h"
#include "ui/SamplePage.h"
#include "ui/ArrangePage.h"
#include "ui/MixerPage.h"
#include "ui/CvPage.h"
#include "ui/RadioPage.h"
#include "ui/CommandPalette.h"
#include "ui/ShortcutSheet.h"
#include "ui/ColourSheet.h"
#include "ui/NotesPanel.h"
#include "ui/ProjectControl.h"
#include "ui/TimingPanel.h"
#include "ui/GroupsPanel.h"
#include "ui/BreakPage.h"
#include "ui/TablePage.h"
#include "ui/LivePage.h"
#include "ui/VisualsPage.h"
#include "StemsJob.h"

class PaulaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
    friend class prv::ui::ProjectControl;
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
public:
    explicit PaulaEditor (PaulaProcessor&);
    ~PaulaEditor() override;

    void paint (juce::Graphics&) override;
    void paintTitle (juce::Graphics&, juce::Rectangle<float> title);
    void paintCustomTitle (juce::Graphics&, juce::Rectangle<float> title);   // MUTATOR / POLAR
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;   // (every page lets go of notes whose keys are up)
    int keyPoll = 0;
    int lastPickedBlock = -1;   // (the block last picked: picking another while a block plays cues it)
    void keyStateFromElsewhere (bool isDown);   // key releases while a plug-in window is in front
    void refreshMeters() { frame |= 1; timerCallback(); }   // (a whole frame: the 30-a-second part too) also used by the screenshot test
    void setView (PaulaProcessor::EditorState::View);
    void notePageKey (int key);   // (Production Workflow item 3) the instrument key that opened the page up now
    int pageKey = 0;              // 1 LOAD, 2 EDIT, 3 PARAMS, 0 none
    PaulaProcessor::EditorState::View pageKeyView = PaulaProcessor::EditorState::View::Pattern;
    void automateControl (int target, int param);   // (v0.86) a control's right-click AUTOMATE: the AUTOMATION panel, on its envelope
    prv::ui::SampleEditor& getSampleEditor() { return sampleEditor; }
    prv::ui::SampleBrowser& getBrowser() { return browser; }
    prv::ui::ParamsPage& getParams() { return params; }
    prv::ui::ArrangePage& getArrange() { return arrange; }
    prv::ui::MixerPage& getMixer() { return mixer; }
    prv::ui::BouncePanel& getBouncePanel() { return bouncePanel; }   // (CP16 review s8; the audit tool)
    prv::ui::RangeExportPanel& getRangeExportPanel() { return rangePanel; }   // (CP17 review s9; the audit tool)
    void askRangeExport();   // RENDER WAV's THE HIGHLIGHTED RANGE
    prv::ui::PixButton& getNewButton() { return newBtn; }   // (tests)
    void clearToNewSong();   // (v0.88) NEW's "Clear": a blank canvas
    prv::ui::RadioPage& getRadio() { return radioPage; }
    prv::ui::SynthPage& getSynthPage() { return synthPage; }
    prv::ui::EnginePage& getEnginePage() { return enginePage; }
    prv::ui::DrumLabPage& getDrumLab() { return drumLab; }
    bool cycleInstrumentPages (int dir);              // (v0.79) Tab: EDIT > EQ/FX > PARAMS > the pattern
    void showLoadMenu();                              // (v0.79) LOAD: SAMPLE, BUILT-IN SYNTH, VST3 / AU, SAVED, MIDI OUT, CV OUT, RECORD
    void makeBuiltinSynth (const std::string& key, int raveType = 0);   // the current instrument becomes SUB / REESE / GRANULAR / RAVE (that sound) - its page opens
    void makeBuiltinSynthNow (const std::string& key, int raveType = 0);   // (PW.4 C06: without asking - an empty instrument, or CLEAR SETTINGS & LOAD)
    prv::ui::MidiOutPage& getMidiPage() { return midiPage; }
    prv::ui::ChoiceBox& getChoice() { return choice; }
    prv::ui::HelpPage& getHelp() { return help; }
    prv::ui::ChordsPage& getChords() { return chords; }
    prv::ui::SamplePage& getSamplePage() { return samplePage; }
    prv::ui::CvOutPage& getCvPage() { return cvPage; }
    prv::ui::CvSourcesPage& getCvSources() { return cvSources; }
    void makeChoppage();                              // (v1.01) the current instrument becomes CHOPPAGE (its own window)
    void makeChoppageNow();                           // (PW.4 C06: without asking)
    void makeCvOutNow();
    void makeCvOut();                                 // the current instrument plays a modular (CV OUT)
    // LOAD's tabs (and the instrument list's right-click): 0 SAMPLES (the browser), 1 VST / AU (the instrument
    // plug-ins), 2 MIDI OUT (the outputs), 3 CV OUT (asks first: it turns the instrument into one), 4 SYNTHS
    // (the built-in synths: SUB, GRANULAR)
    bool showSavedInstruments (int instrument);       // (PW.7, POLAR) LOAD > SAVED INSTRUMENT as a page
    void openLoad (int kind);
    // (Production Workflow item 57) REPLACE - KEEP SETTINGS: what replaces instrument i's sound source - a sample file, a built-in synth,
    // a VST / AU synth (the processor's replaceKeepingSettings does it); from the instrument's right-click and MORE
    void replaceKeepSettings (int instrument);
    void askChangeInstrument();   // (items 23 + 49) CHANGE INSTRUMENT... on the highlighted notes / instrument lane
    void askTriplets();           // (item 27, option 1) TRIPLETS... on one lane's highlighted notes: 3 IN 4 / 8 / 16 LINES
    // (Production Workflow items 16 + 50, D11) song jumps while the song plays: a click on a position or a section's name goes there
    // when the block playing ends (the default) or now, by the setting; the position menu has both, and calls a waiting one off
    bool songJumpClick (int pos);                 // a click: false when the setting is ONLY SELECTS (or the song isn't playing)
    void songJump (int pos, int how);             // how: 0 when this block ends, 1 now, -1 call it off
    static int  jumpClickMode();                  // 0 WHEN THIS BLOCK ENDS, 1 NOW, 2 ONLY SELECTS (app setting)
    static void setJumpClickMode (int);
    void askJumpClickMode();
    void askTranspose();          // (items 23 + 49) TRANSPOSE... the highlighted notes
    std::unique_ptr<juce::FileChooser> replaceChooser;
    bool loadTabsShown() const;
    int  loadTabShown() const;                        // the tab lit (-1 = none shown)
    void openChords (int slot = -1);                  // CHORDS (Cmd+3; EDIT CHORDS... in the chord list)
    void renderTo (const juce::File&, bool stems, bool anyway = false);   // RENDER WAV after the questions (tests call it directly)
    void recordAutomation();                          // REC AUTO: called by the timer
    void toggleHelp();                                // HELP (F1, Cmd+/)
    enum BounceFx { BounceNoFx = 0, BounceInstrumentFx, BounceMixerFx, BounceAllFx };
    bool bounceSelection (int fx);
    void showBouncePanel();   // (CP18 review s6) the BOUNCE dialog on screen, wired to the editor - every bounce and RESAMPLE renders there
    void askAfterBounce (int slot);                   // RESAMPLE: and then? (slice, GRANULAR, crunch, reverse)
    bool afterBounce (int slot, int what);            // (1 slice, 2 GRANULAR, 3-5 crunch, 6 reverse)                    // the highlighted area to a new instrument (a BounceFx)
    // RESAMPLE: the highlighted area (or, with none, the whole block) with all its FX to a new
    // instrument in one go - cut to its length, a slice a beat (a line when short), BEAT SYNC'd
    void setFollowClock (bool on);                    // FOLLOW MIDI CLOCK (the View menu)
    bool followClockOn() const { return proc.followClock.load(); }
    bool resampleChop();
    void askBounce();                                 // (CP16 review s8) the BOUNCE dialog
    int  captureNow();                                // CAPTURE (Cmd+R): what was played into the pattern; notes written
    void showMeterColourMenu (bool forSpectrum);      // right-click a level meter / the spectrum: its colour
    std::function<void()> openAudioSettings;          // the app's Audio/MIDI Settings (the standalone sets it)
    void openSample();                                // SAMPLE (Cmd+4): record audio into the instrument
    void toggleSample();                              // Cmd+4: open it, or close it
    prv::ui::PatternEditor& getPattern() { return pattern; }
    prv::ui::SequencePanel& getSequence() { return sequence; }
    prv::ui::Spectrum& getSpectrum() { return spectrum; }
    prv::ui::AutomationPanel& getAutomation() { return automation; }
    void clickPlay (bool song) { (song ? playSongBtn : playBlockBtn).onClick(); }   // (tests: the SONG / BLOCK buttons)
    prv::ui::InstrumentPanel& getInstruments() { return instruments; }
    bool exportSamplesTo (const juce::File& folder, int& written, juce::String& error);
    // the File menu (the standalone's menu bar; tests)
    void newSong();
    void loadSong();                                  // the file window
    void openLoadPanel();                             // (PW.15) LOAD: the latest projects, NEW, BROWSE
    void saveSong();
    void saveSongAs (const juce::String& newName = {}, const juce::File& suggested = {});
    void saveAsChosen (const juce::File&, bool windowAsks);
    // (PG-006) the song's name edited where it is shown
    void renameSongInPlace();
    void renameSong (const juce::String& name);
    void mouseDoubleClick (const juce::MouseEvent&) override;
    juce::String newerFormatNote;   // (Beta 3) said with SAVED when the song was written in the newer file format
    juce::Rectangle<float> songNameRect;
    std::unique_ptr<juce::TextEditor> songNameEdit;
    void exportMod();
    void exportWav();
    juce::File mp3Start();
    void exportMp3();   // (PF-020) which quality, where, then ProjectControl::makeMp3
    void exportSamples();
    void setFullVelocity (bool on);                   // FULL VEL: ignore the controller's velocity (play at 127)
    void setFollowInstrument (bool on);
    void setGridLines (int lines);
    void chooseGrid();                                  // (v0.92) GRID's menu: every 2 / 4 / 8 / 16 lines
    PaulaProcessor& paulaProcessor() { return proc; }
    void touchedControl (int target, int param);       // (v0.92) a control moved: the automation list picks it
    struct { int controls = 0, reports = 0, refreshes = 0; double ms = 0; } lastBurst;   // (PW.9, PB-034) the last time many moved at once (for the log)
    void recordPluginAutomation();   // (Test Build 4, issue #4) a plug-in's own controls moved in its window: follow / REC AUTO
    void showTouchedAutomationMenu();   // (Test Build 4, issue #3) Cmd+Alt+A: the last control touched - its automation's menu
    std::pair<int, int> lastTouched { -1, -1 };
    void chooseCaptureQuantise();                      // CAPTURE QUANTISE: as played (Mxx) or every 1/2/4/8 lines
    void setCaptureQuantise (int lines);
    static juce::String quantiseName (int lines);
    void showSeparationMenu();
    void showGrooveMenu();                            // GROOVE (bottom row): the song's feel, then how much
    void setGroove (int kind, int amount);                        // SEP: right-click a machine button (or the View menu)
    void setSeparation (float v01);
    float separation() const { return sepSlider.value; }               // FOLLOW INSTRUMENT: a click on a note picks its instrument
    void setNoteOffs (bool on);                       // NOTE-OFFS: recording writes OFFs at all
    bool fullVelocityOn() const { return proc.fullVelocity.load(); }
    bool writeSongTo (const juce::File&, bool checkChanged = true);   // SAVE to that file (the song takes the file's name), in the background
    bool loadSongFrom (const juce::File&, const juce::File& recovered = {});   // LOAD from that file, now (recovered: the song an autosave is of)
    void openSong (const juce::File&);                // LOAD as the menus do it: read in the background, then put in
    // autosave (the standalone app): every couple of minutes when something changed; after a
    // crash it offers the autosave back
    void startAutosave();
    void endAutosave();                               // a clean quit
    bool recoverAutosave (int which = 0);             // (the RECOVER answer; 1: the spare; tests too)
    prv::Autosave* getAutosave() { return autosave.get(); }
    bool saveNow() { const bool ok = saveSongDirect(); finishSaving(); return ok && lastSaveOk; }   // tests: SAVE, and wait for it
    void waitForSave();                               // a save still being written: wait for it (quitting, loading)
    // (CP7 review s2B, tests) a failure planted in the older file's copy before a newer-format save (the copy's file given): true = fail
    static std::function<bool (const juce::File&)>& backupFaultHook() { static std::function<bool (const juce::File&)> h; return h; }
    // (CP8 review C; tests) after the copy reports success, before it is checked: a planted fault in what was written (a flipped byte,
    // a short copy) - the byte-for-byte check must catch it
    static std::function<void (const juce::File&)>& backupTamperHook() { static std::function<void (const juce::File&)> h; return h; }
    // (CP8 review C) the two files hold exactly the same bytes - read side by side a megabyte at a time (never the whole file in memory);
    // false when either can't be read through
    static bool sameBytes (const juce::File& a, const juce::File& b);
    void finishSaving() { waitForSave(); finishPendingSave(); }   // (tests: and its result now)
    bool isSaving() const { return saving; }
    // SHARED FOLDER: songs shared between computers through Dropbox / iCloud / OneDrive
    static juce::File sharedFolder();                 // "" = none set (on this computer)
    static juce::File sharedSongsFolder();            // <shared>/Paula's Revenge/Songs
    static juce::Array<juce::File> sharedFolderCandidates();   // the synced folders found on this computer
    void chooseSharedFolder();                        // File > Shared Folder...
    bool setSharedFolder (const juce::File&);         // (and tests)
    void openShared();                                // File > Open from Shared Folder...
    void saveToShared();                              // File > Save to Shared Folder
    void saveDiagnostics();                           // Help > Save Diagnostics Report...
    // STEMS: the instrument's sample split into drums, bass, other and vocals (four new instruments)
    void splitStems();                                // (asks BEST or FAST)
    bool startStems (prv::stems::Quality);
    void stemsFinished (bool ok, const juce::String& error, std::shared_ptr<prv::stems::StemResult>, int from);
    prv::StemsJob& stemsJob() { return stemJob; }
    bool stemsShowing() const { return stemsPanel.isVisible(); }
    bool saveSongDirect();
    void setStatus (const juce::String&);           // the status line (also the app: output changes)

    void refreshAll();   // (also used by the tests)

private:
    // saving in the background (the pattern and the music carry on)
    std::thread saveThread;
    bool saving = false, lastSaveOk = false;
    juce::Time knownFileTime;                         // the song's file as this app last wrote / read it
    // (PW-WP3) a song read from the disk, on any thread, and put in on this one
    struct ReadSong { juce::File file; std::unique_ptr<prv::Song> song; juce::String err, sha; juce::StringArray notes; juce::Time time; juce::int64 bytes = 0; bool ok = false; std::shared_ptr<prv::ui::ProjectControl::Opened> opened; };
    static std::shared_ptr<ReadSong> readSongFile (const juce::File&, const juce::File& from);
    bool putIn (ReadSong&);
    int openToken = 0;
    enum class Changed { Look, Ignore };              // (PW.15, NEW-112) the song's own file: if something else changed it, that version is kept aside first; another name: written as asked
    int saveTries = 0;                                // (changed again while it was being saved: once more)
    std::function<void()> afterSave;                  // (what waits for this save: opening another project)
    void askNameTaken (const juce::File&, std::function<void()> overwrite);
    void guardUnsaved (const juce::String& doing, std::function<void()>);   // unsaved changes: save them, leave them, or stay
public:
    static juce::File keptAsideFolder();              // versions of songs' files that something else had written, before a save took their place
private:
    struct SaveResult { bool ok; juce::File file; uint64_t id; double ms; size_t bytes; juce::String why; bool changed = false; juce::String sha, keptOther; std::shared_ptr<prv::SaveExtras> extras; int level = 0; };
    struct { juce::File file; juce::int64 size = -1; juce::Time time; int level = 0; } levelKnown;   // (PW.9, E01)
    int levelOf (const juce::File&);
    void noteLevel (const juce::File&, int level);
    void saveFinished (const SaveResult&);
    std::mutex saveMutex;
    std::optional<SaveResult> pendingSave;
    void finishPendingSave();
    void startSaving (const juce::File&, Changed = Changed::Ignore);
    prv::StemsJob stemJob;
    struct StemsPanel : juce::Component
    {
        prv::ui::PixButton cancel { "CANCEL" };
        StemsPanel() { addAndMakeVisible (cancel); }
        std::function<juce::String()> title, stage, left;
        std::function<double()> progress;
        void paint (juce::Graphics&) override;
        void resized() override;
    } stemsPanel;
    double lastTimerMs = 0;
    int lastRadioState = 0; int64_t lastRadioDry = 0;   // (the log: the radio's changes)
    void timerCallback() override;
    void applyOptions();

    static juce::String songNameFor (const juce::File&);   // the song's name: its file's
    void historyRestored (const juce::String&);
    void exportWav (bool stems);

    PaulaProcessor& proc;
    juce::String& knownFileSha = proc.editorState.fileSha;   // ... and what the song's file held then (PW-WP3, R01: contents decide, not dates; PW.15: kept between launches)
    using PixButton = prv::ui::PixButton;
    using NumberBox = prv::ui::NumberBox;
    using PixSlider = prv::ui::PixSlider;
    using PixLabel  = prv::ui::PixLabel;

    // title bar
    PixButton newBtn { "NEW" }, loadBtn { "LOAD" }, saveBtn { "SAVE" }, saveAsBtn { "SAVE AS" };
    PixButton fullVelBtn { "FULL VEL", true }, noteOffsBtn { "NOTE-OFFS", true };
    PixButton autoInstBtn { "AUTO INST", true };   // (item 44: FOLLOW sits in POLAR's transport row beside LOOP)   // (Production Workflow items 31 / 52, D13; POLAR's command row)   // (SAVE MOD / RENDER WAV / EXPORT SAMPLES: the File menu)
    PixButton undoBtn { "UNDO" }, redoBtn { "REDO" }, helpBtn { "HELP", true };
    PixButton zoomOut { "A-" }, zoomIn { "A+" };

    // transport
    PixButton playSongBtn { juce::String::charToString ((juce::juce_wchar) 1) + " SONG" };
    PixButton playBlockBtn { juce::String::charToString ((juce::juce_wchar) 1) + " BLOCK" };
    PixButton stopBtn { juce::String::charToString ((juce::juce_wchar) 2) + " STOP" };
    PixButton editBtn { juce::String::charToString ((juce::juce_wchar) 5) + " EDIT", true };
    PixButton captureBtn { "CAPTURE" };
    PixButton followBtn { "FOLLOW", true };
    PixButton loopBtn { "LOOP", true };
    PixButton panelsBtn { "PANELS", true };
    NumberBox tempoBox { "BPM", 32, 255, 125 }, speedBox { "SPD", 1, 31, 6 }, octBox { "OCT", 0, 6, 3 }, stepBox { "STEP", 0, 16, 1 };
    PixLabel  posLabel;

    // paula strip
    PixButton a500Btn { "A500", true }, a1200Btn { "A1200", true }, a4000Btn { "A4000", true }, cleanBtn { "CLEAN", true };
    PixButton s950Btn { "S950", true }, s1000Btn { "S1000", true };
    PixButton steppedBtn { "STEPPED", true }, eightBitBtn { "8-BIT", true }, crunchBtn { "8CH GRIT", true }, ledBtn { "LED", true };
    PixLabel  ledLabel { {}, false };
    PixSlider sepSlider { "SEP" }, volSlider { "VOL" };   // (not shown: they hold SEP and VOL)
    NumberBox volBox { "MON", 0, 100, 100 };   // (PW.4 C04: MONITOR, 0 .. 100 %)
    std::unique_ptr<prv::Autosave> autosave;

    // song strip
    PixButton viewBtn { "BIG VIEW", true };
    PixButton mixerBtn { "MIXER", true };
    int syncedBlock = -1, syncedPos = -1;   // (PF-003) the block and song position as last shown
    PixButton skinBtn { "DARK", true }, specBtn { "SPECTRUM", true }, fx2Btn { "FX2", true }, recAutoBtn { "REC AUTO", true }, grooveBtn { "GROOVE", true }, radioBtn { "RADIO", true }, autoBtn { "AUTOMATION", true }, liveBtn { "LIVE", true };
    PixButton phrasesNavBtn { "PHRASES", true };   // (PW.15, the owner) beside TABLE: the selected instrument's phrases; again goes back
    void openPhrases();
    prv::ui::LoadPanel loadPanel;
    PixButton tableNavBtn { "TABLE", true };   // (PG-023, Test Build 4) POLAR's bottom row: the TABLE page, a permanent key
    PixLabel  statusLabel;
    // (UI-2) MUTATOR / POLAR: the approved modern layout of this window (docs/gui/accepted/ui1). The keys below are its
    // own: the command palette, the File menu's exports, the overflow menus and the cursor's track
    PixButton menuBtn { juce::String::fromUTF8 ("\xe2\x98\xb0") }, saveModBtn { "SAVE MOD" }, renderWavBtn { "RENDER WAV" }, exportSamplesBtn { "EXPORT SAMPLES" };
    PixButton fileMoreBtn { "MORE" }, viewMoreBtn { "MORE" };
    NumberBox trkBox { "TRK", 1, 16, 1 };
    struct ModernRects { juce::Rectangle<float> title, songBox, cpu, clock, sepText, sepVal, volText, volVal, patternPlate, masterText, masterVal, autosaveNote, nav, tools, toolText, footer, patternBar, patternFoot; } mr;
    juce::String chromeShown;                // (POLAR) the words of the tools row and the pattern's foot, as last drawn
    // (POLAR Design A, revision 2 - approved 9 Dec 2026; POLAR only until the owner has reviewed it) the master volume as a
    // dial beside its meters, the playback model as a dropdown, the grouped menu on the three-bar key
    struct MasterDial : public juce::Component
    {
        explicit MasterDial (PaulaEditor& e) : ed (e) { setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        PaulaEditor& ed;
        float dragStart = 0, wheelAccum = 0;
    } masterDial { *this };
    PixButton audioBtn { "AUDIO  A500" };
    bool polarR2 = false;                                 // (the last layout was POLAR's revision 2)
    void layoutPolarR2 (juce::Rectangle<int>& main);
    void leavePolarR2();                                  // (another skin: what revision 2 hid or changed, back)
    void showAudioModelMenu (juce::Component* drawInside = nullptr);
    PixButton* audioMenuKey (int id);                     // (PG-020) the key an AUDIO entry presses: 1-6 models, 101-104 options
    void updateAudioKeyText();                            // AUDIO shows the model in use
    void rememberRecent (const juce::File&);
public:
    // (PW.4 C04) the top-right dial is MONITOR: the listening level, 0 .. 100 % (the processor's, never in the mix or an export)
    void setMasterPercent (int percent, bool say = true);     // 0..100, as the VOL slider and box set it
    int  masterPercent() const { return juce::roundToInt (volSlider.value * 100.0f); }
    static juce::String monitorStatus (int percent);
    void showAppMenu (juce::Component* drawInside = nullptr); // the grouped menu (PROJECT, IMPORT & EXPORT ...); drawInside: tools, with no screen
    juce::PopupMenu buildAppMenu();                           // (tests) the same menu, not shown
    juce::PopupMenu buildAudioModelMenu();                    // (tests) AUDIO's list, not shown: PLAYBACK MODEL, PLAYBACK OPTIONS
    void audioMenuChosen (int id);                            // an entry of that list chosen (as the shown menu does it)
    static juce::StringArray recentPaths();                   // ... and those that don't
    static juce::StringArray recentSongs();                   // most recent first; only files that still exist
    void showAbout();
    void showAudioModelMenuForTest (juce::Component* drawInside) { showAudioModelMenu (drawInside); }
    bool isPolarR2() const { return polarR2; }
    // (Mac feedback MF-003; POLAR) SONG / BLOCK lit as LOOP is, while their playback mode runs: from the player's published mode
    // (a click, a key, MIDI, a song that ended), never from the last click, and never both. Other skins: never lit, as before
    void syncPlayKeys();
    // (tools and tests only) false: POLAR keeps the checkpoint 3 layout - for before / after screenshots and measurements
    inline static bool polarR2Enabled = true;
    float patternRowHeightForTest() const { return pattern.rowHeightForTest(); }
    float patternRowsAreaForTest() const { return pattern.rowsAreaForTest(); }
    juce::Rectangle<int> patternBoundsForTest() const { return pattern.getBounds(); }
    juce::Rectangle<int> audioKeyBoundsForTest() const { return audioBtn.getBounds(); }
private:
    std::vector<PixButton*> fileOverflow, viewOverflow;   // (the keys that went into MORE at this width)
    bool engineWide = false, inEngineWideCheck = false;
    juce::uint32 lastSongPress = 0;   // (PG-012: SONG twice quickly = from the beginning)   // (UI-4: a synth page that needs the window's width)
    prv::ui::TipWindow tips { this };   // (Beta 2: tooltips under the modern / heritage skins only)
    bool modernUi = false;                                // (the last layout was the modern one)
    int cpuShown = -1;                                    // (the CPU figure as drawn: repaint when it changes)
    // (Production Workflow item 56, D15) POLAR's playback clock beside CPU: the time heard / one pass of the song (or the block played)
    juce::String clockText() const;
    // (Production Workflow items 22 + 54, POLAR proof) the INSTRUMENTS list's usage and activity, and the selected instrument's tracks
    // outlined - 30 times a second from the timer; the song's usage recomputed twice a second and at once on another block
    void tickActivity();
    prv::InstrumentUsage actUsage;
    int actUsageBlock = -2, actFrame = 0;
    juce::String clockShown;
    prv::SongTimeline clockSong, clockBlock;
    int clockBlockOf = -1;
    double clockComputedMs = 0.0;
public:
    PixButton modBtn { "MODULATION", true };              // (PW.6: the project's modulation matrix, beside MIXER)
    prv::ui::PolarNav nav;                                // (PW.6: POLAR's permanent navigation bar)
    prv::ui::ModMatrix matrix;
    int navTrack = 0, navGroup = 0, navInsert[4] {};       // (the group, and each kind of channel's insert, last shown: a track's, a group's, a send's, the master's)
    void goNav (int where);
    void refreshNav();
    int  mixerChannel = 0;                                // (0 .. 26: the mixer channel whose bank the mixer's dock shows)
    void followChannel (int bank);
    void openRoute (int bank, int source, int route);     // a destination's OPEN: the page it is on, its source picked in the dock
    void openMatrix (int bank = -1);
    PaulaProcessor::EditorState::View matrixReturn = PaulaProcessor::EditorState::View::Pattern;
    juce::String navInstrumentText (int i) const;
    void pickNavInstrument (int i);
    // (PW.7, the approved POLAR) the bottom row's FULL SCREEN, and the pattern's own bar: FX2, ARRANGER, PATTERN FOCUS (the panels away) - each
    // presses the key or menu command that has always done it
    PixButton fullBtn { "FULL SCREEN" }, barFx2Btn { "FX2" }, barArrBtn { "ARRANGER" }, barFocusBtn { "PATTERN FOCUS" };
    void layoutPatternBar (juce::Rectangle<int> row);
    void paintPatternFrame (juce::Graphics&);
    juce::String focusText() const;          // "KEYS: PATTERN" ...
    PixButton homeBtn { "HOME" };                         // (Production Workflow item 53: POLAR's transport row, beside MIXER)
private:
    juce::String songShown;                               // (the song's name and unsaved dot as drawn)
    void initModern();
    void layoutModernChrome (juce::Rectangle<int>& main);
    void layoutModernPanels (juce::Rectangle<int>& main, int fold);
    void paintModern (juce::Graphics&);
    void paintModernBack (juce::Graphics&);    // (cached: what changes only with the layout)
    void paintModernPlate (juce::Graphics&);
    void paintModernFront (juce::Graphics&);   // (the read-outs over it)
    juce::Image modernBack;
    juce::String modernBackKey;
    void tickModern();
    prv::ui::LogoMark logoMark;                // (PW.10, item 25)
    bool logoWanted = prv::ui::LogoMark::wanted(), logoReduced = false, logoHidden = false; int logoCheck = 0;
    bool logoCheckHook = false; std::function<bool()> logoReduceHook;   // (tests: no window on the screen; what the system says)
    void tickLogo();
    juce::String logoRestsBecause() const; bool logoRecording() const;   // (PW.12)
    void setAnimatedLogo (bool);
    void setModernKeysBuffered (bool);
    void showOverflow (PixButton& from, const std::vector<PixButton*>& keys);
public:
    static float modernScaleFor (int w, int h, int uiZoom);   // (tests) the modern layout's scale at a window size
    int cpuPercent() const;                                   // (tests) the CPU read-out: the audio callback's share of its time
    bool isModernLayout() const { return modernUi; }
private:

    prv::ui::PatternEditor pattern;
    prv::ui::ArrangeLane lane;
    prv::ui::TrackBankBar bankBar { proc, pattern };   // (Beta 3.1)
    prv::ui::NotesPanel notes { proc };                 // (Beta 3.1: PF-021 / PF-022)
    prv::ui::TimingPanel timing { proc };               // (Production Workflow D16 DIAGNOSTIC)
public:
    void openNotes (bool feedback);
    bool keyFromPluginWindow = false;   // (PB-010) a key from a plug-in's window is being handled: no side section takes it
    prv::ui::NotesPanel& getNotes() { return notes; }
    prv::ui::ProjectControl projects { *this, proc };   // (PW-WP3: storage places, the song's project, its notes file, archives)
    void openStorage (prv::ui::StoragePage::Tab);
    juce::File placeOr (prv::storage::Place, const juce::File& usual);
    juce::File exportsFolder (const juce::File& usual);
    int openDone = 0;                                   // (the last song asked for that came in, or couldn't be)
    bool opening (int token) const { return openDone < token; }
    PaulaProcessor::EditorState::View storageReturn = PaulaProcessor::EditorState::View::Pattern;
    prv::ui::TimingPanel& getTiming() { return timing; }
    prv::ui::GroupsPanel groups { proc };               // (mixer stage 5: the GROUPS page)
    prv::ui::GroupsPanel& getGroups() { return groups; }
    void openGroups();       // (POLAR: the mixer's GROUPS view; another skin: the GROUPS page)
    void openGroupsPage();   // (the GROUPS page - other skins; kept, with its tests, until the review of the GROUPS view)
    void openTiming();   // (D16 DIAGNOSTIC: the timing and latency page over the current page)
    void chooseLatencyMode();   // (D16) STUDIO <-> PERFORMANCE (asks before taking any effect out)
    // (NEW-062 Option B) the song's AUTOMATION LANE TIMING: legacy (a tick early, as saved before) <-> corrected - asks first, one undo step
    void chooseAutomationTiming();
    void setAutomationTiming (bool legacy);
    static juce::String automationTimingText (const prv::Song&);
    static bool notesLegacy (const prv::Song&);
    // (PB-008, NEW-065) how this song is played: right-click SONG
    static juce::String antiClickText (const prv::Song&, double rate, prv::PaulaOptions::Model); static juce::String gritShutText (const prv::Song&); void chooseAntiClick(); static juce::String noteReleaseText (const prv::Song&); void setNoteRelease (bool on); void setPlayChoices (int antiClickMs, bool gritShut);
    static juce::String noteTimingText (const prv::Song&); void chooseNoteTiming(); void setNoteTiming (bool legacy);   // (NEW-102, NEW-103)
    void setLatencyMode (bool performance, bool takeOutHighLatency);   // (the choice made; also the tests')
    bool autosaveOn() const;                             // (PF-019)
    void setAutosaveOn (bool);
    prv::ui::TrackBankBar& getBankBar() { return bankBar; }
private:
    prv::ui::PadPanel pads;
    bool padsBeside = false;   // (the pads beside the pattern: no sidebar)
    prv::ui::SequencePanel sequence;
    prv::ui::BlockPanel blockPanel;
    prv::ui::InstrumentPanel instruments;
    prv::ui::Spectrum spectrum;
    prv::ui::AutomationPanel automation { proc };
    prv::ui::BouncePanel bouncePanel { proc };   // (CP16 review s8: BOUNCE - what, mode A / B / C, what happens, the render)
    prv::ui::RangeExportPanel rangePanel { proc };   // (CP17 review s9: RENDER WAV's THE HIGHLIGHTED RANGE - a WAV per lane, lined up)
    float shownClockBpm = -1;
    prv::ui::CrtOverlay crtOverlay;
    prv::ui::DragReadout dragReadout;   // the value beside whatever is being dragged
    prv::ui::CommandPalette palette;    // Cmd+K
    prv::ui::ShortcutSheet shortcuts;   // (PW.8 C) Help > Keyboard Shortcuts...
    juce::String schemeSaid;            // (a scheme that could not be read at the start, said once)
    prv::ui::ColourSheet colours;       // (PW.9 s5) DISPLAY & APPEARANCE > Colour Scheme...
public:
    void applyScheme (const prv::ui::scheme::Scheme&);   // every colour of the app from it, at once; nothing else
    void showColours();
private:
    prv::ui::FoldBar seqFold { "SEQUENCE" }, blockFold { "BLOCK" }, instFold { "INSTRUMENTS" };
    // (PB-002, Beta 3.1) section-specific keyboard focus
    struct FocusClicks : juce::MouseListener { PaulaEditor* ed = nullptr; void mouseDown (const juce::MouseEvent&) override; } focusClicks;
    juce::Component* focusComponent();
    juce::Component* pageComponent();
public:
    void setFocusSection (PaulaProcessor::FocusSection);
    void paintOverChildren (juce::Graphics&) override;
private:
    struct TitleClicks : juce::MouseListener { PaulaEditor* ed = nullptr; void mouseDown (const juce::MouseEvent&) override; } titleClicks;
    void showSidebarMenu();
    bool cancelLearning();                   // a hosted plug-in's LEARN, if one is armed
    int foldBeforeShowAll = 0;
    bool seqSpread = false;   // SHOW ALL spread the sequence over the main area
public:
    bool sequenceSpread() const { return seqSpread; }
private:
    unsigned frame = 0;                 // (60 frames a second: the meters, scopes and play line every one, the rest every other)
public:
    void setSkin (int skinId);          // SKIN: 0 WORKBENCH, 1 DARK, 2 KICKSTART 1.3, 3 HIGH CONTRAST
    void setCrt (bool on);
    void setScopes (bool on);
    // SMARTER LAYOUT: fold a sidebar panel to its title (1 SEQUENCE, 2 BLOCK, 4 INSTRUMENTS); TABS: one open at a time
    void foldPanel (int bit, bool folded);
    void setSidebarTabs (bool on);
    // THE ARRANGER (was THE LANE: the song as coloured clips over the pattern) and the PADS (sixteen instrument pads beside it)
    void setLane (bool on);
    void setPads (bool on);
    bool laneOn() const { return proc.editorState.showLane; }
    bool padsOn() const { return proc.editorState.showPads; }
    prv::ui::ArrangeLane& getLane() { return lane; }
    prv::ui::PadPanel& getPads() { return pads; }
    void setSequenceShowAll (bool on);   // SHOW ALL: the sequence takes the whole sidebar
    bool sequenceShowAll() const { return (proc.editorState.sidebarFold & 7) == 6; }
    int  sidebarFold() const { return proc.editorState.sidebarFold; }
    bool sidebarTabs() const { return proc.editorState.sidebarTabs; }
    // Cmd+K
    void showPalette();
    prv::ui::CommandPalette& getPalette() { return palette; }
    void showShortcuts();
    std::vector<prv::ui::PaletteItem> paletteItems();
    std::function<void (std::vector<prv::ui::PaletteItem>&)> addAppCommands;   // the app's menu commands (the standalone app sets it)
    bool scopesOn() const { return pattern.scopesShown(); }
    int  skinId() const { return proc.editorState.skin; }
    bool crtOn() const { return proc.editorState.crt; }
    void showSkinMenu();
private:
    prv::ui::SampleEditor sampleEditor;
    prv::ui::SampleBrowser browser;
    prv::ui::ParamsPage params;
    prv::ui::SynthPage synthPage;
    prv::ui::MidiOutPage midiPage;
    prv::ui::EnginePage enginePage { proc };
    prv::ui::DrumLabPage drumLab { proc };               // (item 34) where the page above is, for a TWISTED DRUM LAB
    void showEnginePages();                              // the one the instrument needs
    void setUpDrumLab(); void dropDrumPattern (int pattern, int block, int line, int track, bool replace); void exportDrumPattern (const prv::DrumExportAsk&);
    struct DragNote : juce::Component { juce::String text; juce::Rectangle<int> target; void paint (juce::Graphics&) override; } drumDrag;
  public:
    // (MOD-V4 B, M-1) the modulation dock under a focused page: POLAR, an instrument's EDIT (a built-in synth) or its EQ / FX page - the
    // tracker's panels hidden while it shows (restored on leaving), the instrument's bank at the bottom. -1: no dock here
    prv::ui::BankDock bankDock { proc };
    int modulationDockBank() const;
    juce::Rectangle<int> notesArea (const juce::Component& page) const;   // (PW.7) over HOME: the whole of the pattern's panel, the arranger too
    bool modDockWanted = false;   // (the earlier layout, M-5 off: opened from a control's right-click; an app preference, "modDock")
    bool mixerModOpen = false;    // (M-5) MIXER MODULATION open: the mixer's bank under the strips (not saved)
  public:
    void setMixerModulation (bool on);
    bool mixerModulationOpen() const { return mixerModOpen; }
  private:
    inline static PaulaEditor* dockHookOwner = nullptr;
    void setModDock (bool on);
  private:
    prv::ui::PixButton loadTab[5] { prv::ui::PixButton ("SAMPLES", true), prv::ui::PixButton ("SYNTHS", true), prv::ui::PixButton ("VST / AU", true),
                                    prv::ui::PixButton ("MIDI OUT", true), prv::ui::PixButton ("CV OUT", true) };
    juce::SharedResourcePointer<prv::ui::PolarMenuLook> polarMenuLook;
    prv::ui::PixButton loadClose { "CLOSE" };          // (PW.7, POLAR) LOAD INTO INSTRUMENT's heading line, over its tabs
    juce::Rectangle<float> loadTitleArea;
    bool synthTilesOpen = false;
  public:
    prv::ui::TilePage synthTiles;                      // (PW.7) its SYNTHS page
  private:
    bool tabsLaidOut = false;                         // (the layout had the tabs: redone when that changes)
    prv::ui::ChoiceBox choice;
    prv::ui::HelpPage help;
    prv::ui::ChordsPage chords;
    prv::ui::SamplePage samplePage;
    prv::ui::CvOutPage cvPage;
    prv::ui::CvSourcesPage cvSources;
    prv::ui::RadioPage radioPage { proc };
    prv::ui::BreakPage breakPage { proc };
    prv::ui::TablePage tablePage { proc };   // (v0.99) an instrument's TABLE
    PaulaProcessor::EditorState::View phraseReturn = PaulaProcessor::EditorState::View::Pattern;
    PaulaProcessor::EditorState::View tableReturn = PaulaProcessor::EditorState::View::Pattern;
    prv::ui::LivePage livePage { proc };
    prv::ui::VisualsPage visualsPage { proc };
    PaulaProcessor::EditorState::View liveReturn = PaulaProcessor::EditorState::View::Pattern, visualsReturn = PaulaProcessor::EditorState::View::Pattern;
    PaulaProcessor::EditorState::View breakReturn = PaulaProcessor::EditorState::View::Pattern;
public:
    void openBreak();
    void showConditionMenu();          // ?xy on the highlighted notes
    void setFillLatch (bool on);       // FILL stays on (Shift+F2)
    void setHoldKeys (bool on);        // HOLD KEYS (F4): notes stay on after their keys come up
    bool fillLatched = false;
    prv::ui::BreakPage& getBreakPage() { return breakPage; }
    prv::ui::TablePage& getTablePage() { return tablePage; }
    void openTable();
    prv::ui::LivePage& getLivePage() { return livePage; }
    prv::ui::VisualsPage& getVisualsPage() { return visualsPage; }
    void openLive();
    void openVisuals();
private:
    PaulaProcessor::EditorState::View radioReturn = PaulaProcessor::EditorState::View::Pattern;
    PaulaProcessor::EditorState::View sampleReturn = PaulaProcessor::EditorState::View::Pattern;
    PaulaProcessor::EditorState::View fxReturn = PaulaProcessor::EditorState::View::Params;
    PaulaProcessor::EditorState::View instrPageReturn = PaulaProcessor::EditorState::View::Pattern;   // (PF-018)
    int paramsForPlugin = -1;   // the plug-in instrument whose filter / envelopes the PARAMS page shows
    PaulaProcessor::EditorState::View chordsReturn = PaulaProcessor::EditorState::View::Pattern;
    PaulaProcessor::EditorState::View helpReturn = PaulaProcessor::EditorState::View::Pattern;
    prv::ui::ArrangePage arrange;
    prv::ui::MixerPage mixer;
    prv::ui::OutputMeter outMeter;
    using View = PaulaProcessor::EditorState::View;
    View returnView = View::Pattern;

    std::unique_ptr<juce::FileChooser> chooser;
    bool lastDirty = false;
    juce::String statusText;
    int statusTimer = 0;
    bool showPanels = true;
    bool lastPlaying = false;
    int lastSeq = -1;

    // REC AUTO: what each learned control was last seen at, and what was last written
    float recSeenTrack[prv::kMaxTracks][prv::kTrackKnobs];
    float recSeenInst[prv::kMaxInstruments][prv::kInstrumentKnobs];
    int   recLastTrack[prv::kMaxTracks][prv::kTrackKnobs];
    int   recLastInst[prv::kMaxInstruments][prv::kInstrumentKnobs];
    bool  recPass = false;           // this pass has an undo step already
    float targetValue (const prv::AutoTarget&);   // a learned control's value now (-1 = can't tell)
    void  setDirectAudition (bool);   // (PW CP2 review s3: live audition)
public:
    void  goHome();                   // (Production Workflow item 53: HOME)
private:
    void  recordValue (int track, char letter, float value, int& lastWritten);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PaulaEditor)
};
