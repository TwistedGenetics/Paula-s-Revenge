#pragma once
#include <chrono>
/*
    Session — CHOPPAGE without a host: the 8 slots, loading, slicing, badges,
    slice settings, patterns, history, memories, the break browser, Akaize
    render, bounce, and save / restore. Owns the audio Engine.

    Threads
      * audio:   process() only (lock-free, never waits)
      * control: everything else, from any non-audio thread (UI, MPC param
                 changes, the MPC worker). Guarded by one mutex.
      * worker:  decoding and analysis. Results are installed by poll(), which
                 the host calls regularly from a control thread (desktop: a UI
                 timer; MPC: its worker loop).
*/
#include "choppage/Engine.h"
#include "choppage/AudioFile.h"
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>

namespace bc
{
    class Session
    {
    public:
        enum class Status { empty, loading, ready, missing, unreadable };
        static const char* statusText (Status);

        struct Slot
        {
            Status status = Status::empty;
            std::string file;               // "" for the built-in demo / renders kept in memory
            bool demo = false;
            ContentPtr content;
            SlotProgram program;             // what plays (pattern = current or original)
            Pattern current, original;
            std::vector<Pattern> history;
            int historyPos = -1;
            bool showOriginal = false;
            std::array<std::optional<Pattern>, kMemories> memories;
            bool gridSlicing = false;
            float sensitivity = 0.62f;
            int gridPerBar = 16;
            int muteGroup = 0;                 // 0-3 (kept when another file loads)
            double loopBpm = 0.0;              // AKAIZE SYNC: hand-set loop tempo (0 = the break's own)
            int fullBars = 0;                  // the file's length in bars; longer than 2: only a 2-bar window is used
            int window = 0;                    // the window's first bar (0-based)
            uint32_t version = 0;
            std::string unread;                // (Paula, PW.14) the saved block of a break that isn't loaded (yet, or not found): kept as it was
            std::string standsFor;             // (Paula, PW.14) this one plays in place of a missing file of the same name: the path that was asked for
            std::string asLoaded;              // (Paula, PW.14) standing in, as it was when it loaded: unedited, the song's own block (unread) is what is saved
            struct Before { std::string file, unread, standsFor, asLoaded; Status status = Status::missing; };
            std::shared_ptr<const Before> before;   // (Paula, PW.14) while a break found again loads: what it goes back to if that file can't be read
            std::string failedPath;            // (Paula, PW.14) ... and the file that couldn't
        };

        struct BrowserEntry { std::string path, name; double bpm = 0, seconds = 0; int bars = 0; bool isDir = false; bool isUp = false; bool isPreset = false; };

        enum class SliceField { pitch, gate, stretch, reverse, stutter, trans, xfade, level };

        using Decoder = std::function<std::shared_ptr<SampleData> (const std::string& path, AudioFile::Status&)>;

        Session();
        ~Session();

        // ---- setup ------------------------------------------------------------------------------
        void prepare (double sampleRate, int maxBlock);
        /** Desktop: decode with JUCE (FLAC, MP3...). Default: AudioFile::load (WAV / AIFF). */
        void setDecoder (Decoder d);
        /** Where Akaize renders and bounces are written. */
        void setDataFolder (const std::string& folder);
        const std::string& getDataFolder() const { return dataFolder; }

        // ---- audio thread ------------------------------------------------------------------------
        void process (float* left, float* right, int n, const MidiMsg* midi, int numMidi,
                      const Engine::Host&, const Engine::Settings&) noexcept;
        Engine& engine() noexcept { return eng; }

        // ---- control side --------------------------------------------------------------------------
        /** Installs finished loads, frees unused audio, handles pattern-memory notes. Call often. */
        void poll();
        bool isBusy() const;
        void waitUntilIdle (int timeoutMs = 10000);

        /** (Paula, PW.14) A break that isn't found, found again: the file at `path`, with the slot's own chops, patterns and settings. */
        /** Also for one that another file stands in for. A file that can't be read leaves the slot as it was (Slot::failedPath). */
        void relink (int slot, const std::string& path);
        /** (Paula, PW.14) The file standing in for a missing one is the one wanted: from now on it is the slot's own. */
        void acceptStandIn (int slot);
        const Slot& slot (int i) const { return slots[(size_t) clampv (i, 0, kSlots - 1)]; }
        int  selectedSlot() const noexcept { return eng.selectedSlot.load(); }
        /** (0.17.4) the selected break's tempo, 0 when it's empty: safe on any thread (slot() is the message thread's) */
        double selectedBpm() const noexcept { return eng.publishedBpm[(size_t) clampv (selectedSlot(), 0, kSlots - 1)].load(); }
        void selectSlot (int);
        int  selectedSlice() const noexcept { return selSlice; }
        void selectSlice (int, bool audition = true);
        bool editingAll() const noexcept { return editAll; }
        void setEditingAll (bool b) { editAll = b; ++uiVersion; }
        uint32_t version() const noexcept { return uiVersion.load(); }

        void loadFile (int slot, const std::string& path);
        void loadDemo (int slot);
        void clearSlot (int slot);
        void reslice (int slot, bool grid, float sensitivity, int gridPerBar);
        /** Slicing settings kept for the slot's next load (no reslice now). */
        void setSlicing (int slot, bool grid, float sensitivity, int gridPerBar);

        float getSliceValue (SliceField, bool all) const;
        void  setSliceValue (SliceField, float, bool all);
        void  toggleMute (int slice);
        void  setBadge (int slice, Badge);
        void  moveMarker (int marker, int position);
        void  addMarker (int position);
        void  deleteMarker (int marker);
        /** The start of the drum hit nearest `position` within ±radius samples (where the level jumps most, moved
            back to the zero crossing just before it), in the selected break. position itself if there is none. */
        int   snapToHit (int position, int radius, bool* found = nullptr) const;

        void rollPattern (Style, float amount, bool layers);
        void rollFx (float amount);
        void historyBack();
        void historyForward();
        void setShowOriginal (bool);
        void setPatternLength (int bars);
        void toggleStep (int step, Badge lane);
        void setStepSlice (int step, int slice);     // -1 = rest (MPC step knobs)
        void swapStep (int step);
        void toggleLock (int step);
        void setFxStep (int step, FxType, int rate);
        void cycleFxRate (int step);
        /** 0.17: a step's NOTE PROB / FX PROB (a cond:: value; 0 = ALWAYS). */
        void setStepCondition (int step, bool fxRow, int condition);
        void saveMemory (int memory);
        void recallMemory (int memory);
        void saveOriginalToMemory (int memory);   // the break as recorded, no FX
        void clearMemory (int memory);
        void clearPattern();
        void resetToOriginal();      // pattern = the break as recorded, FX lane empty (undoable)

        // ---- break browser ----------------------------------------------------------------------------
        /** Scans `folder` (and its sub-folders, 3 deep) on the worker; entries sorted by BPM then name. */
        /** Browser audition: decodes the file here (the caller's thread, never the audio thread) and loops it dry
            until another file, auditionStop() or a load. Returns false if the file can't be read. */
        /** Mute group of a break (0-3): breaks in the same group cut each other, different groups play together.
            It belongs to the slot, so loading another file keeps it. */
        void setMuteGroup (int slot, int group);
        int  muteGroup (int slot) const;

        bool audition (const std::string& path);
        void auditionStop();
        std::string auditioning() const { return auditionPath; }
        void scanFolder (const std::string& folder);
        // One folder only, for browsing: ".." first (unless folder == top), then its sub-folders (A-Z), then its breaks.
        void listFolder (const std::string& folder, const std::string& top);
        // In "/" (the device's root) list only these folders (the drives), not the system's.
        void setRootFolders (std::vector<std::string> names) { std::lock_guard<std::recursive_mutex> l (mutex); rootFolders = std::move (names); }
        std::vector<BrowserEntry> browserEntries() const;
        std::string browserFolder() const;
        bool browserScanning() const { return scanning.load(); }

        // ---- renders -------------------------------------------------------------------------------------
        /** AKAIZE RENDER: Akaizer (S-series cyclic) stretch of the slot's break to `targetBpm`
            (or by `stretchPercent` when targetBpm <= 0), cycle length in samples. The result replaces
            the slot's audio, slices scaled, badges kept, and is written to the data folder. */
        /** AKAIZE render settings: Akaizer v1.2's, as Twisted-Timestretch sets them. */
        struct AkaizeRender
        {
            bool   sync = true;            // stretch = loop BPM / target BPM (else stretchPercent)
            double targetBpm = 170.0;      // the host's tempo (or TARGET BPM with no host)
            double stretchPercent = 100.0; // 25 .. 2000
            int    cycleLength = 800;      // 20 .. 2000 samples
            int    cycleFreq = 51;         // 20 .. 2050 cps (the caller links it to the length unless MANUAL)
            double pitch = 0.0;            // semitones of repitch before the stretch, -24 .. 24
            bool   inTime = false;         // AKAIZE MODE IN TIME: 100% (the length kept), the grains and pitch only
        };
        /** Renders the break the Akaizer way (16-bit, exactly as the original computes it), writes
            Renders/<name>_akaized.wav and loads it back into the slot (slices moved, settings and pattern kept). */
        bool akaizeSlot (int slot, const AkaizeRender&);
        bool akaizeSlot (int slot, double targetBpm, double stretchPercent, int cycleLength);   // (older form)
        /** LOOP BPM of a break for SYNC: set by hand, or 0 for the tempo found when it loaded. */
        void   setLoopBpm (int slot, double bpm);
        // The break's own tempo (what it plays at against the MPC's tempo): found when it loads, set here when wrong.
        void   setBreakBpm (int slot, double bpm);
        double breakBpm (int slot) const;
        double loopBpm (int slot) const;
        // Breaks longer than 2 bars: only 2 bars are used, from bar window + 1 (it loads again, sliced afresh).
        static constexpr int kWindowBars = 2;
        void setWindow (int slot, int firstBar);
        int  window (int slot) const   { return slot >= 0 && slot < kSlots ? slots[(size_t) slot].window : 0; }
        int  fullBars (int slot) const { return slot >= 0 && slot < kSlots ? slots[(size_t) slot].fullBars : 0; }      // what SYNC uses (the hand-set one, else the break's own)
        bool   loopBpmSet (int slot) const;
        /** One pass of the selected break's pattern, rendered with these settings. */
        std::shared_ptr<SampleData> bounce (const Engine::Settings&, double bpm, double sampleRate);

        // ---- state ---------------------------------------------------------------------------------------
        std::string saveState() const;
        void loadState (const std::string&);

        // ---- UNDO / REDO for everything (0.17) ------------------------------------------------------------
        /** The wrapper calls this often (its timer) with every parameter's plain value (performance controls such
            as the FX pads left at 0): once the breaks, slices, patterns, memories or parameters have settled into
            something new (a quarter of a second without change, nothing loading), the state before is an undo step.
            Loads, reslices, renders, pattern rolls and every knob are steps. */
        void undoCheckpoint (const std::vector<float>& params);
        /** One step back / forward. Returns the parameter values to put back (empty: nothing to undo / redo).
            current: the parameters now. A change that hasn't settled yet is made a step first, so UNDO straight
            after an edit takes that edit back. */
        std::vector<float> undo (const std::vector<float>& current = {});
        std::vector<float> redo (const std::vector<float>& current = {});
        bool canUndo() const;
        bool canRedo() const;

        // UI pads / transport (atomics on the engine)
        void setPlaying (bool b) { eng.uiPlay = b; }
        bool isPlaying() const { return eng.playingSlot.load() >= 0; }
        void setPadHeld (int pad, bool held) { if (pad >= 0 && pad < kFxPads) eng.uiPad[(size_t) pad] = held; }

    private:
        std::vector<SamplePtr> auditionKeep;   // buffers the audio thread may still hold
        std::string auditionPath;
        struct Job { int slot; std::string path; std::optional<std::string> restore; bool grid; float sens; int gpb; int window = 0; };
        struct Done { int slot; std::string path; ContentPtr content; AudioFile::Status status; std::optional<std::string> restore; int fullBars = 0; int window = 0; };

        struct UndoState
        {
            std::array<Slot, kSlots> slots;
            int selected = 0;
            std::vector<float> params;
            std::string key;              // what it is, to tell a change
        };
        std::string undoKey (const std::vector<float>& params) const;
        UndoState undoCapture (const std::vector<float>& params) const;
        void undoRestore (const UndoState&);
        void undoFlush (const std::vector<float>& current);
        std::vector<UndoState> undoStack, redoStack;
        std::optional<UndoState> undoNow;        // the state as last committed
        std::string undoPendingKey;
        std::chrono::steady_clock::time_point undoPendingSince;

        void workerLoop();
        void installContent (int slot, ContentPtr, const std::string& path, bool demo, const std::string* restore);
        void publish (int slot);
        void changed (int slot);
        std::string slotBlock (const Slot&) const;
        void pushHistory (Slot&, const Pattern&);
        ContentPtr withBadges (const SlotContent&, const std::array<Badge, kMaxSlices>&) const;
        ContentPtr withSlices (const SlotContent&, const SliceTable&) const;
        void keep (const ContentPtr& c) { keepAlive.push_back (c); }

        Engine eng;
        std::array<Slot, kSlots> slots;
        std::vector<ContentPtr> keepAlive;
        mutable std::recursive_mutex mutex;
        int selSlice = 0;
        bool editAll = false;
        std::atomic<uint32_t> uiVersion { 1 };
        std::string dataFolder;
        double sr = 44100.0;

        // worker
        Decoder decoder;
        std::thread worker;
        std::mutex qMutex;
        std::condition_variable qCv;
        std::deque<Job> jobs;
        std::deque<Done> done;
        std::vector<std::string> rootFolders;
        struct ScanJob { std::string folder, top; bool flat = false; std::vector<std::string> only; };
        std::deque<ScanJob> scanJobs;
        bool quit = false;
        std::atomic<int> pending { 0 };
        std::atomic<bool> scanning { false };
        std::vector<BrowserEntry> browser;
        std::string browserDir;
    };

    /** The analysis that turns a decoded break into slot content (used by Session and the tests). */
    ContentPtr analyseBreak (const SamplePtr& buf, bool grid, float sensitivity, int gridPerBar, const std::string* restore,
                             bool fileSlices = true);   // a REX file's own slice points when it has them
}
