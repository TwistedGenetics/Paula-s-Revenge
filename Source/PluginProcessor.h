// Paula's Revenge - audio processor (shared by the plugin and the standalone app)
#pragma once
#include <memory>

#include <JuceHeader.h>
#include <source_location>
#include "Diagnostics.h"
#include <deque>
#include "engine/Song.h"
#include "engine/Player.h"
#include "engine/GainGlide.h"
#include "engine/ClockSync.h"
#include "engine/Recorder.h"
#include "engine/LowEnd.h"
#include "engine/MuteSolo.h"
#include "History.h"
#include "PluginUndo.h"
#include "PluginHost.h"
#include "MidiOutHost.h"
#include "ChordPrefs.h"
#include "RadioHost.h"

namespace prv { class DrumLabSynth; }
struct Ui2Test;
class PaulaProcessor : public juce::AudioProcessor
{
public:
    PaulaProcessor();
    ~PaulaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processChunk (juce::AudioBuffer<float>&, juce::MidiBuffer&);   // (one prepared-size piece of a block)

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Paula's Revenge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- shared state. Lock `lock` for any change to song or player. ------
    // (PR-SW-005) The song's one writer is the message thread, always under `lock`; the audio thread only reads it (the
    // player holds it as const Song*), and workers (saving, the autosave, stems, plug-in loads) get copies or post their
    // results back to the message thread. So the message thread may copy the song without the lock (Save and the
    // autosave do, so the music never waits for a big song). Tests/ProcessorTest.cpp's PR-SW-005 section holds this
    // under ThreadSanitizer: clean, and with PRV_STRESS_RACE=1 (an unlocked write planted on the audio thread) it reports
    juce::SpinLock lock;
    prv::Song song;
    // (before the plug-ins: it listens to them, so it must outlive them)
    PluginUndoWatch pluginUndo { *this };
    prv::PluginHost pluginHost;   // (before the player: plug-ins in the mixer go first)
    prv::MidiOutHost midiHost;
    prv::Player player;
    // (Production Workflow item 55, VDC - PW CP2 review s2) what the screen shows as playing: the row being HEARD. Display only - no
    // audio, meter, export or bounce reads it. audible = the sample clock rendered so far (+ the time since that block, at most one
    // block) - the mixer's compensated latency - the device's output latency (+ its buffer; set by the app, 0 offline) - the manual
    // calibration (ms, app setting "visualOffsetMs", -50 .. +150). The scheduling position stays in player.uiSeqPos / uiBlock / uiLine
    std::atomic<int> deviceOutLatency { 0 };                 // samples (the standalone app: the device's output latency + its buffer)
    std::atomic<int> visualOffsetMs { 0 };                   // the manual calibration
    std::atomic<int> deviceReportedLatency { 0 }, deviceBuffer { 0 };   // (D16 DIAGNOSTIC) deviceOutLatency's two parts, shown apart
    std::atomic<int> deviceInLatency { 0 };                                 // (D16 DIAGNOSTIC) what the device reports for its input
    int64_t audibleClock (bool betweenBlocks = true) const;
    prv::Player::ShownPos shownPosition() const
    {
        auto p = player.shownAt (audibleClock (true));
        if (! p.valid) { p.seqPos = player.uiSeqPos.load(); p.block = player.uiBlock.load(); p.line = player.uiLine.load(); p.playing = player.isPlaying(); }
        return p;
    }
    // (mixer stages 10 / 11) the shared meters as they are heard now: the loudest of each since the clock a view last showed (it keeps its
    // own). The output's clock - the meters' points carry their own delay compensation still to come (Player::meterSpan)
    prv::Player::Meters heardMeters (int64_t& lastShown) const
    {
        const int64_t now = audibleClock (true) + player.latencySamples();
        auto m = player.meterSpan (lastShown, now);
        lastShown = now;
        return m;
    }
    prv::LowEndCheck lowEnd;      // the mixer's LOW-END CHECK: hears the master output (report() from any thread)

    // the song changes under the audio lock: keep what's inside short (swap things in; build, copy and free outside).
    // (PR-AUD-001) every hold longer than Diagnostics::kHoldReportMs is recorded with the caller's file and line
    template <typename Fn> void withLock (Fn&& fn, std::source_location where = std::source_location::current())
    {
        juce::int64 t0, t1;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            t0 = juce::Time::getHighResolutionTicks();   // (from when it has the lock: the hold, not the wait for it)
            fn();
            t1 = juce::Time::getHighResolutionTicks();
        }
        const double ms = (double) (t1 - t0) * 1000.0 / (double) juce::Time::getHighResolutionTicksPerSecond();
        if (ms > prv::Diagnostics::kHoldReportMs) prv::Diagnostics::get().lockHeld (where.file_name(), (int) where.line(), ms);
    }

    // one undo/redo history shared by every page (kept while the window is closed)
    History history { *this };

    // Make the mixer's effect objects match song.mixer (message thread; call after
    // changing an effect type, loading, undo).
    void syncLab (int instrument);
    std::function<std::unique_ptr<prv::Effect> (int, const prv::FxSlot&, double)> lanePlugins (int instrument);
    prv::PluginEffect* lanePluginAt (int instrument, int lane, int insert);   // null: none there, or it isn't loaded
    prv::DrumLabSynth* labAt (int instrument);   // (item 34) the DRUM LAB playing there; null: it isn't one
    void collectFadedEffects();   // (CP11 review A: effects faded out after being removed / replaced, freed off the audio thread)
    void updateMixerEffects();
    // Copy each loaded plug-in's own settings into the song (before saving, rendering, undo steps)
    void capturePluginStates();
    prv::PaulaOptions renderOptions();   // (NEW-108) how a render sounds: the options now, and the sound card's buffer (or the last one's) - every export starts here
    bool pluginLoaded (int slot) const;              // a plug-in slot whose plug-in is running
    prv::PluginEffect* pluginAt (int slot) const;
    // (Modulation V4, MOD-V4 C) the hosted plug-in instance a target names: a slot's plug-in effect, or a plug-in instrument (not a built-in);
    // null when there is none or it hasn't loaded
    juce::AudioPluginInstance* hostedInstanceFor (int target) const;
    // the banks' routes on hosted parameters, found again by their IDs: each route's index brought up to date, or marked missing (kept, moving
    // nothing). Message thread; returns what is missing ("TRACK 3 PRV FX A: CUTOFF - NO PARAMETER cutoff-hz"), kept in hostedMissing too
    std::vector<juce::String> resolveHostedRoutes();   // (and the lanes drawn on hosted parameters)
    // (item 34) one of the five dials of a plug-in on a DRUM LAB's lane, as the lab's own parameter: the plug-in and the parameter's index (nullptr / -1: not one)
    std::pair<juce::AudioPluginInstance*, int> laneDialAt (int target, int param) const;
    float hostedValueNow (int target, int param) const;   // (0 .. 1; -1: not a hosted plug-in's) what a new route swings from
    std::string hostedParamId (int target, int param) const;   // a hosted parameter's ID ("" when the target isn't a loaded hosted plug-in)
    std::vector<juce::String> hostedMissing;
    // force a plug-in slot to load again (DEFAULTS, or after a background load)
    void reloadMixerSlot (int slot);
    // what RENDER WAV uses to make plug-ins
    std::function<std::unique_ptr<prv::Effect> (int, const prv::FxSlot&, double)> pluginFactory();
    std::function<std::unique_ptr<prv::PluginSynth> (int, const prv::Instrument&, double)> synthFactory();
    // plug-in instruments
    prv::PluginSynthImpl* synthAt (int instrument) const;
    prv::MidiOutSynth* midiAt (int instrument) const;
    // the instrument's plug-in (or MIDI output) is running
    bool pluginLoadedInstrument (int instrument) const { return const_cast<PaulaProcessor*> (this)->player.synths().at (instrument) != nullptr; }
    juce::String instrumentError (int instrument) const;   // why it isn't
    // every MIDI-out instrument: all notes off now (STOP when already stopped)
    void midiPanic();
    // the last CC that came in on a MIDI input (for LEARN CC); serial counts them
    std::atomic<int> lastCcNumber { -1 }, ccSerial { 0 };
    void reloadInstrumentPlugin (int instrument);

    // (CP8 review A) which song is open: a number no other song (loaded, new, reopened - in this or another window) has had in this run
    // of the app. Effect ids are unique within a song only, so the FX clipboard keeps the number of the song an effect was cut from: a CUT
    // effect pasted into that same song MOVES (its id and automation follow); anywhere else it is a new effect with a new id
    static uint64_t nextSongInstance() { static std::atomic<uint64_t> n { 0 }; return ++n; }
    uint64_t songInstance = nextSongInstance();
    // (mixer stage 9) MUTE and SOLO, DAW-style through the groups (MuteSolo.h): the user's choices; applyMuteSolo() works out what each
    // track plays (the Player's mute flags) - after any change to them, to the tracks' or groups' destinations, or to the track count
    // (Production Workflow D16) STUDIO (full delay compensation, the screen with what's heard - the default, every start) or PERFORMANCE
    // (the keys straight out - DIRECT - for the least playing latency; the song's tracks stay lined up; with consent, effects later than
    // kPerfHighLatencyMs taken out while performing - by their identity, so another effect put in their slot is never taken out - and put
    // back on leaving). Nothing about the sound changes without the owner choosing it; leaving restores the keys and the effects
    static constexpr double kPerfHighLatencyMs = 5.0;
    std::atomic<int> latencyMode { 0 };                  // 0 STUDIO, 1 PERFORMANCE
    // (message thread) the effects taken out with consent: each by its id and what it is (an id a slot gives again to another effect
    // put there is never mistaken for it)
    struct PerfSkip { uint32_t id = 0; prv::FxType type = prv::FxType::None; std::string key; };
    std::vector<PerfSkip> perfSkippedIds;
    bool perfDirectBefore = false;                       // the keys' DIRECT setting before PERFORMANCE
    bool performing() const { return latencyMode.load() == 1; }
    std::vector<int> highLatencySlots();                 // effects reporting more than kPerfHighLatencyMs now
    void enterPerformance (bool takeOutHighLatency);
    void leavePerformance();
    void refreshPerformanceSkip();                       // (after any change to the effects: the mask follows the effects' ids)
    int  playingLatencySamples() const;                  // what a key played now waits for: the device, and the tracks' or instruments' delay
    juce::String bufferAdvice() const;                   // a buffer size for playing, against the one in use
    prv::MuteSolo muteSolo;
    void applyMuteSolo()
    {
        // (item 41) while an instrument is soloed, that SOLO is the one in force: the mixer's track and group SOLOs wait (kept, and back
        // when the instrument SOLO goes); a track's own MUTE still wins, as for every SOLO (MuteSolo rule 3), and a group's MUTE (rule 4)
        const bool byInstrument = player.instSolo.load() != 0;
        for (int t = 0; t < prv::kMaxTracks; ++t)
        {
            const bool s = t < song.numTracks ? (byInstrument ? muteSolo.trackMute[t] : muteSolo.silent (song.mixer, t)) : false;
            if (player.mute[t].load() != s) player.mute[t] = s;
        }
    }
    // (Production Workflow item 41) SOLO by instrument, as the mixer's SOLO keys (MuteSolo rule 7): a click is exclusive (that instrument
    // alone; again: no SOLO), CMD / CTRL adds or removes it. Not an edit (no undo step, not saved): a working aid, as the mixer's SOLO
    void toggleInstrumentSolo (int instrument, bool additive)
    {
        if (instrument < 0 || instrument >= prv::kMaxInstruments) return;
        const uint64_t bit = (uint64_t) 1 << instrument, m = player.instSolo.load();
        player.instSolo = additive ? (m ^ bit) : (m == bit ? 0 : bit);
        applyMuteSolo();
    }
    bool instrumentSoloed (int instrument) const
    {
        return instrument >= 0 && instrument < prv::kMaxInstruments && ((player.instSolo.load() >> instrument) & 1) != 0;
    }
    // Replace the whole song (loading). Stops playback.
    juce::StringArray refreshStretches();       // STRETCH: refit stretched instruments to the tempo (message thread)
    void replaceSong (prv::Song&& newSong);
    // (PF-015) the whole song exchanged for `other`, which gets the song as it was: every effect and plug-in is made again
    // from the new song, as when a song is loaded. Playback stops. The undo history is kept (the whole-song undo step uses this).
    void exchangeSong (prv::Song& other);   // (a song without its own chord table gets the global set)
    // (Production Workflow item 9; CP12 review priority 1) TRACK ORDER: track `from` moved to place `to` (those between move up or down
    // one), every reference with it (SongOps applyTrackOrder) and everything the engine holds for it - its effects' instances (plug-ins
    // keep their state), lines, EQ, modulation, mute / solo - so the song plays exactly as before. One undo step. Made while stopped:
    // false (nothing changed) while playing, or when nothing would move. applyTrackOrder is the step itself (undo / redo use it: it
    // stops playback first, as a whole-song step does)
    bool moveTrack (int from, int to);
    bool applyTrackOrder (const std::array<int, prv::kMaxTracks>& perm);
    prv::ChordTable globalChords = prv::loadGlobalChords();
    // output fade (0..1): the standalone app fades out, switches the output device, fades back in
    std::atomic<float> outputGainTarget { 1.0f };
    // (PW.4 C04) MONITOR: the listening level (0 = silence .. 1 = unity, never above), the top-right dial. Applied last, to what goes to
    // the device's outputs 1-2 only: after the master (its processing, fader, the safety limiter), the meters and RESAMPLE; never in a
    // render, export, stem or bounce (those run the player on their own, without it). An app preference ("monitorLevel"), not the song's
    void  setMonitor (float level);
    float monitor() const { return monitorLevel.load (std::memory_order_relaxed); }

    // SAMPLE: recording the input (or the app's own output) into an instrument
    prv::TakeRecorder recorder;
    // INTERNET RADIO: straight to the output with its own VOL; GRAB / SAMPLE take it raw
    prv::RadioNetSwitch radioNet;
    prv::RadioDirectory radioDirectory { radioNet };
    prv::RadioPlayer radio { radioNet };
    juce::HeapBlock<float> radL, radR;   // (audio thread: what the radio played this block)
    prv::VintageAdc vintage;                    // SAMPLE's AMIGA / S950 modes (CLEAN: off)
    void setVintage (const prv::VintageSettings&);
    void allocateVintage (int n);

    // CV out (an ES-9's outputs 3-16) and AUTO-TUNE's input
    juce::HeapBlock<float> cvBuf[prv::kCvOutputs];
    prv::DelayLine cvDelayLine[prv::kCvOutputs / 2], musicDelayLine;   // CV DELAY
    std::atomic<bool> cvActive { false };       // the song sends CV and the device has the outputs for it
    std::atomic<int>  cvTuneInput { 0 };        // the device input (1-16) the tuner listens to; 0 = none
    static constexpr int kTuneRing = 16384;
    float tuneRing[kTuneRing] {};
    std::atomic<int> tuneWrite { 0 };
    int tuneSamples (std::vector<float>& out, int count) const;   // the latest input from the tuner's channel
    prv::CvOutSynth* cvAt (int instrument) const;
    void setCvTest (int instrument, bool on, double volts);      // hold a voltage, gate open (the tuner, AUTO-TUNE)
    enum RecSource { SourceInput = 0, SourceResample = 1, SourceRadio = 2 };
    std::atomic<int>   recSource { SourceInput };
    std::atomic<float> inputGain { 1.0f };      // on the input, before the recorder and the monitor
    std::atomic<bool>  monitorInput { false };  // hear the input through the app
    std::atomic<bool>  fullVelocity { false };  // FULL VEL: MIDI notes play (and record) at 127, whatever the keyboard sent
    std::atomic<bool>  followClock { false };   // FOLLOW MIDI CLOCK: tempo, start, stop and position from the MIDI input
    std::atomic<float> clockBpm { 0 };           // the tempo it's following (0 = no clock coming in)
    void setFollowClock (bool on);
    void setFullVelocity (bool on);             // (and the prefs)
    std::atomic<int>   inputChannels { 0 };     // input channels the audio device gives (0 = none)
    std::atomic<uint32_t> nonFiniteOut { 0 };   // (PR-AUD-015) blocks where NaN / Inf was caught on the way out
    std::atomic<bool>  audioRunning { false };  // processBlock has run recently (a device is open)
    double audioRate() const { return currentRate; }   // the rate the audio runs at (prepareToPlay)
    std::atomic<float> monitorLevel { 1.0f };
    prv::GainGlide monitorGl;                                   // (audio thread: MONITOR glides, as the levels do - PW.4 C03)
    float outputGain = 1.0f;                                    // (audio thread)   // CHORDS: every new song starts with a copy
    juce::String chordReport (const prv::Song&) const;          // after loading: how its chords compare with the global set
    bool isRunningStandalone() const { return true; }   // v0.8: the app is standalone only

    // editor state that should survive closing the window / reloading the set
    // (PB-002, Beta 3.1) which section the keyboard edits: the page (pattern, mixer ...), or a side section that was clicked.
    // Delete, Backspace, cut, copy, paste and the arrows act inside that section and never reach another.
    enum class FocusSection { Page, Sequence, Arranger, Block, Instruments };   // (Instruments: Production Workflow item 38, PB-010 reopened)
    struct EditorState
    {
        FocusSection focus = FocusSection::Page;
        int instrument = 0;     // 0-based
        juce::String fileSha;   // (PW.15, NEW-112) what the song's file held when this app last read or wrote it: kept with the file's name between launches
        int octave = 3;
        int step = 1;
        int block = 0;
        int seqPos = 0;
        int line = 0;
        int track = 0;
        int column = 0;
        bool editMode = false;
        bool follow = true;
        bool fourTrackView = false; // "BIG VIEW": 4 tracks at a time with large text (PF-008: off to start with - 8 tracks a page)
        bool darkSkin = true;         // (written for the earlier versions)
        int  skin = 22;               // POLAR, the app's one look (Theme::kPolar): written so the earlier versions open the song in it too
        bool crt = false;             // CRT: scanlines over the window
        bool scopes = true;           // the tracks' scopes in the pattern's header
        bool modernScopes = false;    // (UI-2, D4) the same in the MUTATOR / POLAR layout: off until turned on
        int  sidebarFold = 0;         // folded sidebar panels: 1 SEQUENCE, 2 BLOCK, 4 INSTRUMENTS
        bool sidebarTabs = false;     // one sidebar panel open at a time
        bool showLane = false;        // THE ARRANGER (was THE LANE): the song as a strip of coloured clips over the pattern
        bool showPads = false;        // PADS: sixteen instrument pads beside the pattern
        int  padBank = 0;             // the pads' bank: 0 = instruments 1-16, 1 = 17-32, 2 = 33-48, 3 = 49-63
        // (Test Build 4, PG-023 / PF-027) the TABLE page: which view (INSTRUMENT TABLE or TABLE BANK) and the bank slot
        // being edited (0-254). The view never changes the instrument's TABLE ON, the song or what plays.
        bool tableBankView = false;
        int  bankSlot = 0;
        enum class View { Pattern, SampleEdit, Browser, Params, Arrange, Mixer, Synth, MidiOut, Help, Chords, Sample, CvOut, CvSources, Radio, Break, Engine, Live, Visuals, Table, Matrix, Storage } view = View::Pattern;
        bool recAuto = false;         // REC AUTO: moving a learned control while EDIT + playing writes its command
        bool recNoteOffs = false;     // step entry (stopped): a released key writes OFF too (playing: always, for plug-ins)
        bool showSpectrum = true;
        bool showAutomation = false;  // AUTOMATION: the envelopes under the pattern (in the spectrum's place)
        int  autoHeight = 0;          // its height in pixels (0 = a third of the pattern's area)
        bool showFx2 = false;         // second effect column (FX2 button)
        int  uiZoom = 0;        // -2..+3 text size adjust
        juce::String lastFolder;      // songs
        juce::String sampleFolder;    // sample browser
        juce::String currentFile;     // where SAVE writes ("" = ask)
        // marked loop in the pattern (lines, inclusive); loopBlock < 0 = none
        // (PF-004) how much of the block the pattern shows at once: 0 = as before (its usual size, scrolling), else the block
        // in 1 / 2 / 4 / 8 pages, the rows sized to fit a page. (PF-005) pageLoop: LOOP follows the page shown.
        int  blockView = 0;
        bool pageLoop = false;
        bool loopOn = false;
        int  loopBlock = -1, loopFrom = 0, loopTo = 0;
        bool sectionLoop = false;     // song play loops the selected position's section
        bool selectionLoop = false;   // LOOP SELECTION: song play loops positions selLoopFrom..selLoopTo
        int  selLoopFrom = 0, selLoopTo = 0;
        // highlighted song positions: seqAnchor .. seqPos (equal = just the one); shared clipboard
        int  seqAnchor = -1, seqSelCursor = -1;   // the range holds while seqPos == seqSelCursor
        // (PW.4 C07) positions picked one by one (Cmd-click in the SEQUENCE list): a selection that needn't be a run - sorted; empty = the
        // range above alone. CLONE IN PLACE gives each its own copy; a plain click or Shift-click goes back to a range
        std::vector<int> seqPicked;
        std::vector<int> seqClip;
        std::vector<prv::SongSection> seqClipSections;
        // (PF-014) the copied block, for PASTE TO BLOCK: COPY BLOCK (the Block Menu, Cmd+Shift+C in the pattern), or the block
        // of the first position copied in the SEQUENCE list / ARRANGER / SONG VIEW - whichever was copied last. A snapshot.
        std::shared_ptr<prv::Block> blockClip;
        int blockClipFrom = -1;        // (its number when copied: for the status line)
        int blockClipPositions = 0;    // (copied with this many song positions; 0 = copied as a block)   // (PF-001) the section dividers that start inside the copied run
    } editorState;

    // MIDI notes jam the current instrument; the editor records them when in edit mode
    std::atomic<int> jamInstrument { 0 };
    // when set (>= 0) MIDI notes play only this region of the instrument (sample editor "SEL KEYS")
    std::atomic<int> jamRangeStart { -1 }, jamRangeEnd { -1 };
    std::atomic<bool> jamRangeLoop { false };
    // a note played on the MIDI keyboard or the laptop keys: for recording (with EDIT on),
    // note-offs from releases, and CAPTURE (what was played, even with EDIT off)
    struct InputNote
    {
        double timeMs = 0;          // Time::getMillisecondCounterHiRes when it was played
        int note = 0, velocity = 100;
        bool on = true;             // false = released
        bool fromMidi = false;
        int instrument = 0;         // the instrument it played
        prv::Player::PlayPos pos;   // where the song was (playing or not)
    };
    bool popMidiNote (InputNote& n);   // message thread: MIDI notes, in order
    // the laptop keys (any page): plays nothing itself, just logs it like a MIDI note
    void keyNoteInput (int note, bool on, int velocity = 100);
    // CAPTURE: the last 2 minutes of notes played (message thread)
    std::deque<InputNote> captureLog;
    void logInput (const InputNote& n);
    std::atomic<int> lastPlayedNote { -1 };    // the last key played (MIDI or laptop keys): CHORDS auditions on it

    // ---- audition player for the sample browser and the sample editor ----
    struct PreviewAudio
    {
        std::vector<float> left, right;   // right empty = mono
        double rate = 44100.0;
    };
    // Starts playing `audio` from `start` to `end` (samples). Returns the
    // previous preview so it is freed on the calling (message) thread.
    // `pitch` speeds it up (2 = an octave higher); playNow = false just loads it.
    std::unique_ptr<PreviewAudio> startPreview (std::unique_ptr<PreviewAudio> audio, int start = 0, int end = -1, bool loop = false,
                                                double pitch = 1.0, bool playNow = true);
    std::unique_ptr<PreviewAudio> stopPreview();
    // (PW.20) BREAK LAB's MIX: its preview through the destination track (Player::Feed). What it takes the place of is freed after the lock, here. goOn: from where the last one is
    void startFeed (std::unique_ptr<prv::Player::Feed> f, bool goOn) { withLock ([&] { std::swap (feed, f); player.setFeed (feed.get(), goOn); }); }
    void stopFeed() { std::unique_ptr<prv::Player::Feed> none; withLock ([&] { player.setFeed (nullptr); std::swap (feed, none); }); }
    void restartPreview (int start, double pitch);   // replay what's loaded (no-op if nothing is)
    void pausePreview();                              // stop but keep it loaded
    bool hasPreview() const { return preview != nullptr; }
    // while set, MIDI notes play the loaded preview at their pitch (MIDI 60 = original)
    std::atomic<bool> midiToPreview { false };
    std::atomic<int>  previewPos { -1 };    // current position, -1 when silent
    // (Production Workflow item 30, PG-036; owner 21 Dec 2026: kept in the song, v43) where each instrument's sample was loaded from:
    // Instrument::sourcePath / sourceRel, saved with the song (only such a song is v43), undone with the instrument, copied with it.
    // The browser opens there to replace it. Only a hint: the sample is always kept in the song. Message thread only
    static std::string portablePath (const juce::File& f) { return f.getFullPathName().replaceCharacter ('\\', '/').toStdString(); }
    // (Production Workflow item 57) REPLACE - KEEP SETTINGS (SongOps planReplaceKeep): instrument i's sound source becomes `made`'s,
    // every setting that isn't the source's own kept. One undo step - the instrument's, or the whole song's when automation on the old
    // source's own controls is bypassed or cleared. `said`: what happened, for the status line. Message thread
    bool replaceKeepingSettings (int instrument, const prv::Instrument& made, juce::String& said);
    // (PW.4 C06) CLEAR SETTINGS & LOAD: instrument i becomes `made` - a new instrument, its own inserts emptied - in one undo step
    // (`made` leaves with the old instrument, freed after the lock)
    void loadClearingSettings (int instrument, prv::Instrument& made, const juce::String& label);
    void noteSampleSource (int instrument, const juce::File& f)
    {
        if (instrument < 0 || instrument >= prv::kMaxInstruments) return;
        withLock ([&] { auto& in = song.instruments[(size_t) instrument]; in.sourcePath = portablePath (f); in.sourceRel.clear(); });
    }
    // where it came from: its path from the song's folder first (the song and its samples moved together), else its full path;
    // an empty File when none is known (an embedded or recorded sample), or the path isn't one this computer can use
    juce::File sampleSourceOf (int instrument) const
    {
        if (instrument < 0 || instrument >= prv::kMaxInstruments) return {};
        const auto& in = song.instruments[(size_t) instrument];
        if (in.sourcePath.empty() || ! in.hasData()) return {};
        if (! in.sourceRel.empty() && editorState.currentFile.isNotEmpty() && juce::File::isAbsolutePath (editorState.currentFile))
        {
            const auto rel = juce::File (editorState.currentFile).getParentDirectory().getChildFile (juce::String (in.sourceRel));
            if (rel.existsAsFile() || rel.getParentDirectory().isDirectory()) return rel;
        }
        const auto abs = juce::String (in.sourcePath);
        return juce::File::isAbsolutePath (abs) ? juce::File (abs) : juce::File();
    }
    // (item 30) saving to a file: each known source written with its path from that file's folder when it is inside it (and its full
    // path brought up to date when only the song-relative one still finds it)
    void prepareSampleSources (prv::Song& copy, const juce::File& songFile) const
    {
        const auto folder = songFile.getParentDirectory();
        for (int i = 0; i < prv::kMaxInstruments; ++i)
        {
            auto& in = copy.instruments[(size_t) i];
            if (in.sourcePath.empty()) { in.sourceRel.clear(); continue; }
            const auto now = sampleSourceOf (i);
            if (now != juce::File() && now.existsAsFile()) in.sourcePath = portablePath (now);
            const auto abs = juce::String (in.sourcePath);
            in.sourceRel = juce::File::isAbsolutePath (abs) && juce::File (abs).isAChildOf (folder)
                         ? juce::File (abs).getRelativePathFrom (folder).replaceCharacter ('\\', '/').toStdString() : std::string();
        }
    }
    std::atomic<float> previewGain { 0.8f };
    std::unique_ptr<prv::Player::Feed> feed;              // (message thread: changed under the lock only)
    // (PB-008 audition study, checkpoint 6) TEST-ONLY: 0 = off, the default and what the app runs (the audition stops dead,
    // as it always has). Above 0, the outgoing sound fades over this many ms on stop, pause, switching sample, restarting
    // and moving the position, while the new one starts at once. Set only by the study tool.
    // (checkpoint 8) DSP-Lab's improved design (BROWSER_RELEASE_DESIGN_R14, handover R15): with both release tails busy the
    // one nearest its end is TAKEN OVER - it carries on in one of two quick slots from the gain it has and ends over 1 ms -
    // instead of being cut; takeover = false keeps checkpoint 6's behaviour (that fade is cut) for comparison. Buffers a
    // fade still reads are kept in a retire list (5 entries: 2 tails + 2 quick + 1) and freed on the message thread once
    // no fade reads them: nothing is ever allocated or freed on the audio thread, and no slot owns a buffer.
    void setAuditionReleaseStudy (double ms, bool takeover = true) { auditionReleaseMs = ms; auditionTakeover = takeover; }
    std::atomic<int> auditionReleases { 0 }, auditionReleasesCut { 0 };   // (study) fades started; fades cut short (slots full)
    std::atomic<int> auditionTakeovers { 0 };          // (study, checkpoint 8) tails moved into a quick slot (1 ms)
    std::atomic<int> auditionRetirePeak { 0 };         // (study, checkpoint 8) the most buffers kept at once
    std::atomic<int> auditionRetireFallbacks { 0 };    // (study, checkpoint 8) the list was full: the fades reading a buffer were cut instead
    // (study, checkpoint 8; message thread) frees the kept buffers no fade reads any more; returns how many. start / stop /
    // pause / restart do it too. The browser's UI timer would call it once the design is approved - not wired: the app
    // never arms the study.
    int reclaimPreviewBuffers();
    int previewBuffersKept();   // (study; message thread) retire-list entries in use

    // mono copy of the output for the spectrum display (message thread reads)
    int readScope (float* dest, int maxSamples);
    std::atomic<uint32_t> songLoads { 0 };   // (MF-007) counted on the message thread at each song load or exchange: the spectrum displays start again empty
    // System Exclusive that came in (an Akai S1000's answers): the message thread takes them one at a time
    bool readSysex (std::vector<uint8_t>& msg);
    void pushSysex (const uint8_t* data, int length);   // (the audio thread; tests)

    prv::ClockFollower clockIn;
    double clockSamples = 0;                     // samples since the start (the clock's time line)
    int sppPos = 0, sppLine = 0;                 // where CONTINUE starts (the last Song Position Pointer)
private:
    double currentRate = 44100.0;
    std::atomic<double> vdcBlockMs { 0.0 };                  // (item 55) when the last block was rendered, and its length
    std::atomic<int> vdcBlockLen { 0 };
    juce::HeapBlock<float> scratchL, scratchR;
    juce::HeapBlock<float> inL, inR;   // the input (SAMPLE)
    juce::HeapBlock<float> vMonL, vMonR, vDecL, vDecR;   // SAMPLE through a vintage sampler: heard / recorded
    int scratchSize = 0;
    int lastBlock = 0, sameBlocks = 0; std::atomic<int> steadyBlock { 0 };   // (NEW-108: the audio thread counts, renderOptions() reads)
    juce::MidiBuffer pieceMidi;   // (PR-AUD-002)
public:
    std::atomic<uint32_t> oversizedBlocks { 0 };   // (PR-AUD-002) host blocks longer than prepared (diagnostics)
private:
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp)
    juce::AbstractFifo midiFifo { 256 };
    InputNote midiNotes[256] {};
    std::unique_ptr<PreviewAudio> preview;
    double prevPos = 0, prevPitch = 1.0;
    int prevStart = 0, prevEnd = 0;
    bool prevLoop = false, prevPlaying = false;
    void renderPreview (float* l, float* r, int n);
    // (PB-008 audition study) a fading outgoing audition reads a buffer owned by 'preview' or, once that has moved on, by
    // the retire list (checkpoint 8): a slot never owns one, so moving a fade between slots frees nothing. Every change to
    // these happens under 'lock' (the audio thread renders under it), so the message thread sees which fades still read
    // a buffer. (Without the lock - PR-AUD-001 - each entry would need reader flags the audio thread clears.)
    struct PreviewRelease
    {
        const PreviewAudio* audio = nullptr;   // what the fade reads
        double pos = 0, pitch = 1.0;
        int start = 0, end = 0, left = 0, len = 1;
        float from = 1.0f;                     // (take-over) the gain the fade had when it was taken over
        bool loop = false;
    };
    static constexpr int kPreviewReleases = 2, kPreviewQuick = 2, kPreviewRetire = kPreviewReleases + kPreviewQuick + 1;
    PreviewRelease prevRel[kPreviewReleases], prevQuick[kPreviewQuick];
    std::unique_ptr<PreviewAudio> prevRetire[kPreviewRetire];
    double auditionReleaseMs = 0.0; bool auditionWithSong = false;   // (the song's ANTI-CLICK: the browser's own player too)
    // (PB-008, song replacement) with ANTI-CLICK on, everything the outgoing song sounds - samples, synths, echoes - fades over 5 ms, and only then is it changed. The message thread
    // asks and waits (80 ms at most; not at all when no audio runs); the audio thread fades and holds silence until the change. No lock is held meanwhile
    static inline int swapNapMs = 1;   // (tests: a machine whose sleeps are long)
    void fadeForSwap(); std::atomic<int> swapFade { 0 }; int swapPos = -1; std::atomic<uint32_t> chunksRun { 0 };
    bool auditionTakeover = true;
    using PreviewBin = std::unique_ptr<PreviewAudio>[kPreviewRetire];
    bool previewBufferRead (const PreviewAudio* a) const;          // a fade (tail or quick) still reads it
    void collectPreviewReleases (PreviewBin& bin);                 // (message thread, under the lock) kept buffers no fade reads
    void releasePreviewNow();                                      // (under the lock; either thread: frees nothing)
    void adoptPreviewBuffer (std::unique_ptr<PreviewAudio>& old);  // a fade still reading 'old' keeps it (the retire list)
    void renderPreviewReleases (float* l, float* r, int n);
    juce::AbstractFifo scopeFifo { 8192 };
    juce::AbstractFifo sysexFifo { 1 << 22 };   // (4 MB: an S950 sample dump comes as one message)
    std::vector<uint8_t> sysexBuf = std::vector<uint8_t> (1 << 22);
    float scopeBuf[8192] {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PaulaProcessor)
};
