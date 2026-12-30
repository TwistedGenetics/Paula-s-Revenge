// Paula's Revenge - hosting VST3 / AU effects in the mixer's insert slots
#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <map>
#include "engine/Effects.h"
#include "engine/PluginSynth.h"
#include "engine/EventQueue.h"
#include "engine/Player.h"

namespace prv { constexpr const char* kChoppageKey = "BUILTIN:CHOPPAGE"; }   // (v1.01) CHOPPAGE: hosted like a plug-in, built in

namespace prv
{
// The song's tempo and transport, for plug-ins (synced delays etc.)
// (PR-AUD-019 / -022) what hosted plug-ins are told about the song: the tracker's own position in beats at the start of
// the block they're processing (Player tells it each chunk), not a sample count scaled by today's tempo - so a tempo
// change doesn't make the beat jump, and jumps, loops and starting mid-song are where the song really is
class HostPlayHead : public juce::AudioPlayHead, public Player::TransportListener
{
public:
    std::atomic<double> bpm { 125.0 }, sampleRate { 48000.0 }, ppq { 0.0 };
    std::atomic<bool> playing { false };
    void chunkTransport (double beats, double beatBpm, bool isPlaying, double rate) override
    {
        ppq.store (beats, std::memory_order_relaxed); bpm.store (beatBpm, std::memory_order_relaxed);
        playing.store (isPlaying, std::memory_order_relaxed); sampleRate.store (rate, std::memory_order_relaxed);
    }
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        const double b = std::max (1.0, bpm.load()), q = ppq.load();
        const double seconds = q * 60.0 / b;   // (at the tempo now: plug-ins go by the beat position)
        p.setBpm (b);
        p.setIsPlaying (playing.load());
        p.setTimeInSeconds (seconds);
        p.setTimeInSamples ((juce::int64) std::llround (seconds * std::max (1.0, sampleRate.load())));
        p.setPpqPosition (q);
        p.setPpqPositionOfLastBarStart (std::floor (q / 4.0) * 4.0);
        p.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 });
        return p;
    }
};

class PluginHost;

// A loaded plug-in in an insert slot
class PluginEffect : public Effect
{
public:
    PluginEffect (PluginHost&, std::unique_ptr<juce::AudioPluginInstance>, HostPlayHead*);
    ~PluginEffect() override;
    void prepare (double sampleRate) override;
    void reset() override;
    void process (float* left, float* right, int numSamples, const float* params, double bpm) override;
    void setParameter (int index, float value01) override;
    int  latency() const override { return plugin->getLatencySamples(); }
    juce::AudioPluginInstance& instance() { return *plugin; }
    void setOffline (bool on) { plugin->setNonRealtime (on); }   // (PR-AUD-025) a render, not live
    std::vector<uint8_t> state();

private:
    PluginHost& host;
    std::unique_ptr<juce::AudioPluginInstance> plugin;
    HostPlayHead* playHead = nullptr;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer midi;
    int blockSize = 512;
    double rate = 48000.0;
};

// A loaded plug-in instrument
class PluginSynthImpl : public PluginSynth
{
public:
    void setOffline (bool on) { plugin->setNonRealtime (on); }   // (PR-AUD-025) a render, not live
    PluginSynthImpl (PluginHost&, std::unique_ptr<juce::AudioPluginInstance>, HostPlayHead*);
    ~PluginSynthImpl() override;
    void prepare (double sampleRate, int maxBlock) override;
    void noteOn (int note, int velocity, int offset) override;
    void noteOff (int note, int offset) override;
    void allNotesOff (int offset) override;
    void pitchBend (int value14, int offset) override;
    void controller (int cc, int value, int offset) override;
    void setParameter (int index, float value01) override;
    void render (float* left, float* right, int numSamples) override;
    int  latency() const override { return plugin->getLatencySamples(); }
    juce::AudioPluginInstance& instance() { return *plugin; }
    std::vector<uint8_t> state();
    void waitLoaded (int ms);   // (NEW-106) CHOPPAGE reads its breaks in the background: a render starts when they are in, or this long after
    std::string incomplete() override;   // (PW.14 review) then each break is asked for itself: loading being over doesn't make them there
    static int breakWaitMs;     // (30 s; tests: shorter)

private:
    void renderPiece (float* left, float* right, int n);   // (PR-AUD-021) one prepared-size piece
    PluginHost& host;
    std::unique_ptr<juce::AudioPluginInstance> plugin;
    HostPlayHead* playHead = nullptr;
    juce::AudioBuffer<float> buffer;
    juce::MidiBuffer midi;
    // (PR-AUD-009) the events queued for the next render: fixed capacity, release priority (EventQueue.h)
    struct RawMidi { int offset = 0; uint8_t data[3] {}; uint8_t len = 3; };
    using RawQueue = EventQueue<RawMidi, 1024>;
    RawQueue queue;
    void add (int offset, uint8_t a, uint8_t b, uint8_t c, int len);
public:
    uint32_t droppedMidi() const { return queue.dropped(); }   // (diagnostics, tests)
private:
    int blockSize = 512;
};

class PluginHost
{
public:
    PluginHost();
    ~PluginHost();

    // (Test Build 4, issue #4) a hosted plug-in's own controls moved in its window: kept on the message thread for the
    // editor (the AUTOMATION list follows, and REC AUTO writes them as envelope points). Changes made on any other thread
    // are not kept - among them the player's own envelopes and knob commands (the audio thread), so playback is never
    // recorded back as if a hand had moved the control. Only the address is kept: it is compared, never followed.
    struct ParamEvent { const juce::AudioProcessor* plugin = nullptr; int index = -1; float value = 0; int kind = 0; uint32_t order = 0; };   // kind 0 value, 1 grab, 2 let go
    struct ParamWatch : public juce::AudioProcessorListener
    {
        // (PW.9, PB-034) one entry a control, its last value: a preset in an Audio Unit reports every control there is, some more than once, and each
        // report used to be worked through on its own. `order`: which was heard last. `reports`, `refreshes`: how many came (for the log)
        std::vector<ParamEvent> events;
        std::map<std::pair<const void*, int>, size_t> where;
        uint32_t order = 0; int reports = 0, refreshes = 0;
        void audioProcessorParameterChanged (juce::AudioProcessor* p, int index, float v) override { add ({ p, index, v, 0 }); }
        void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor* p, int index) override { add ({ p, index, 0.0f, 1 }); }
        void audioProcessorParameterChangeGestureEnd (juce::AudioProcessor* p, int index) override { add ({ p, index, 0.0f, 2 }); }
        void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override { if (juce::MessageManager::existsAndIsCurrentThread()) ++refreshes; }
        // (PW.6 corrections, R03) LEARN: the controls grabbed and let go by hand in this plug-in's window (gestures only: a value alone can be
        // the player's own modulation come back - an Audio Unit tells of every change, whoever made it). Compared, never followed
        const juce::AudioProcessor* learnFrom = nullptr;
        std::vector<ParamEvent> grabs;
        void add (const ParamEvent& e)
        {
            if (! juce::MessageManager::existsAndIsCurrentThread()) return;
            if (e.kind != 0 && learnFrom != nullptr && e.plugin == learnFrom && grabs.size() < 1024) grabs.push_back (e);
            if (e.kind == 0) ++reports;
            if (events.size() >= 32768) return;
            if (e.kind == 0)
            {
                const auto [it, isNew] = where.try_emplace ({ e.plugin, e.index }, events.size());
                if (! isNew) { events[it->second].value = e.value; events[it->second].order = ++order; return; }
            }
            events.push_back (e); events.back().order = ++order;
        }
    } paramWatch;
    // in the order they were last heard
    std::vector<ParamEvent> takeParamEvents()
    {
        std::vector<ParamEvent> out; out.swap (paramWatch.events); paramWatch.where.clear();
        std::stable_sort (out.begin(), out.end(), [] (const ParamEvent& a, const ParamEvent& b) { return a.order < b.order; });
        return out;
    }

    juce::AudioPluginFormatManager formats;
    juce::KnownPluginList known;
    HostPlayHead playHead;

    // ---- the list of effect plug-ins on this computer (remembered between runs)
    void startScan();                           // in the background
    bool isScanning() const { return scanning.load(); }
    juce::String scanStatus() const;            // e.g. "SCANNING 12 OF 80: VALHALLA..."
    std::vector<juce::PluginDescription> effects() const;   // effects only, sorted by name
    std::vector<juce::PluginDescription> instruments() const;   // instruments only, sorted by name
    juce::StringArray failedFiles() const;
    std::function<void()> onScanFinished;       // (message thread)
    void saveList();

    // the child copy of the app that looks at one plug-in file ("--prv-scan format file out.xml")
    static bool isScanChild (const juce::StringArray& args);
    static void runScanChild (const juce::StringArray& args);

    static std::string keyFor (const juce::PluginDescription& d) { return d.createIdentifierString().toStdString(); }
    // the plug-in a song's key means here (another computer's song: matched by format, name and id;
    // or the same name in the other format, *sameFormat false then)
    bool findDescription (const std::string& key, juce::PluginDescription& out, bool* sameFormat = nullptr) const;
    static bool splitKey (const juce::String& key, juce::String& format, juce::String& name, juce::String& uid);
    void fail (const std::string& key, const juce::String& why);   // (errors[key], and the log)

    // ---- making the effect for a slot. Null when the plug-in isn't available here
    // (the slot then passes audio through). `slot` >= 0 allows loading in the
    // background for plug-ins that can't load instantly; onAsyncReady(slot) then fires.
    std::unique_ptr<Effect> create (int slot, const FxSlot&, double sampleRate);
    std::function<void (int slot)> onAsyncReady;
    // a plug-in instrument for an instrument slot (null = not available here). (NEW-039) `instrument` >= 0 allows loading in
    // the background, as for effects; onAsyncSynthReady(instrument) then fires (-1: a render's copy, now or not at all)
    std::unique_ptr<PluginSynth> createSynth (int instrument, const Instrument&, double sampleRate);
    std::function<void (int instrument)> onAsyncSynthReady;
    juce::String lastError (const std::string& key) const;

    // ---- the plug-in's own window
    void openEditor (juce::AudioPluginInstance&, const juce::String& title);
    void closeEditor (juce::AudioPluginInstance&);
    bool isEditorOpen (juce::AudioPluginInstance&) const;
    bool isPutAway (juce::AudioPluginInstance&) const;           // (PW.6, UI-01) minimised: hidden, still open
    std::function<void (const juce::String& window)> onPutAway;  // ... said by the app
    void closeAllEditors();
    // (v1.01 II) a plug-in whose editor lives in the instrument's page, not a window (CHOPPAGE): its editor, made
    // once and kept here; onDockGone tells the page to let go of it just before it's deleted (the plug-in is going)
    static bool docks (juce::AudioPluginInstance&);
    juce::AudioProcessorEditor* dockedEditor (juce::AudioPluginInstance&);

    // ---- (Test Build 4 owner feedback: NEW-037, NEW-038, PG-025) the shared native editor presentation, for effects and
    // instruments alike. A page's editor area (ui/PluginEditorArea) is a Presenter: it embeds a plug-in's editor and opens
    // its DETACHed window. The host keeps the rules: one editor per plug-in at a time (an embedded one, or one in a window);
    // editors go before their plug-in does; a window is found by itself, never by the plug-in's address, so a late close
    // can't take away an editor made since; presenters hear when plug-ins were made, replaced or removed. None of it touches
    // a processor: presenting an editor never makes a plug-in again, resets it or changes its settings.
    struct Presenter
    {
        virtual ~Presenter() = default;
        virtual void releaseEditorFor (juce::AudioPluginInstance&) = 0;            // let go of (delete) an editor of it, now
        virtual bool holdsEditorFor (juce::AudioPluginInstance&) const = 0;        // an editor of it is embedded here
        virtual void windowClosed (juce::AudioPluginInstance&, int place) = 0;     // its window (opened for `place`) was closed by hand
        virtual void windowLost (int place) = 0;                                   // ... closed because its plug-in went
        virtual void detachRequested (juce::AudioPluginInstance&) = 0;             // its window asked for elsewhere (OPEN PLUG-IN WINDOW)
        virtual void instancesChanged (bool newSong) = 0;                          // plug-ins made, replaced or removed
        uint64_t presenterId = 0;                                                  // (the host's: a window names its presenter by this)
    };
    void addPresenter (Presenter&);
    void removePresenter (Presenter&);
    // plug-ins were made, replaced or removed (a load, a background load finishing, DEFAULTS, UNDO, a new song): every
    // presenter looks again. On the message thread; from another thread it is posted there
    void instancesChanged (bool newSong = false);
    // its editor, made for a presenter (its own editor, or the generic one when it has none); null if an editor of it
    // already exists somewhere (a presenter calls prepareEmbed first)
    static std::unique_ptr<juce::AudioProcessorEditor> makeEditor (juce::AudioPluginInstance&);
    // before a presenter embeds an editor of fx: fx's window (if any) closes and every other presenter lets go of its editor
    void prepareEmbed (juce::AudioPluginInstance&, Presenter& by);
    // DETACH: fx's editor in its own window, opened by `owner` for `place` (any embedded editor of it goes first), placed
    // over the app's window and kept in front of it
    void openWindow (juce::AudioPluginInstance&, const juce::String& title, Presenter* owner, int place);
    void closeWindowsOf (Presenter&);    // (a presenter going: the windows it opened)
    juce::DocumentWindow* windowFor (juce::AudioPluginInstance&) const;   // (tests)
    juce::Component::SafePointer<juce::Component> appWindow;            // the app's window: plug-in windows open over it
    uint32_t staleWindowCloses = 0;      // (diagnostics, tests) a window's close handled after the window had already gone
    struct KeyRouter : juce::KeyListener   // keys typed in a plug-in's editor (in a window or a page) go on to the app
    {
        explicit KeyRouter (PluginHost& h) : host (h) {}
        bool keyPressed (const juce::KeyPress& k, juce::Component*) override { return host.onWindowKey != nullptr && host.onWindowKey (k); }
        bool keyStateChanged (bool down, juce::Component*) override { if (host.onWindowKeyState) host.onWindowKeyState (down); return false; }
        PluginHost& host;
    };
    KeyRouter keyRouter { *this };
    std::function<void (juce::AudioPluginInstance&)> onDockGone;
    std::function<void()> onShowDocked;   // its window asked for (EDIT, OPEN PLUG-IN WINDOW): show the page instead

    // parameters, for LEARN and for showing what a knob controls
    static juce::String parameterName (juce::AudioPluginInstance&, int index);
    // (Modulation V4, MOD-V4 C) a parameter's stable ID (the format's own: VST3's ParamID, AU's address - JUCE's HostedParameter); "" when it
    // has none. A modulation route or lane names a hosted parameter by this, never by its index or name alone
    static juce::String parameterId (juce::AudioPluginInstance&, int index);
    static int parameterIndexForId (juce::AudioPluginInstance&, const juce::String& id);   // -1: no such ID
    static std::vector<float> parameterValues (juce::AudioPluginInstance&);

    int maxBlock = 512;
    bool showWindows = true;   // (tests without a screen turn this off)

    std::map<juce::AudioPluginInstance*, std::unique_ptr<juce::AudioProcessorEditor>> docked;
    // (Modulation V4, MOD-V4 C, M-9) where each plug-in's window was last (its window opens there again; per plug-in while the app runs)
    std::map<const juce::AudioPluginInstance*, juce::Point<int>> windowPos;
    // keys typed while a plug-in's window is in front go on to the app (so the computer keyboard
    // keeps playing notes while you tweak a sound); text boxes inside the plug-in still get theirs
    std::function<bool (const juce::KeyPress&)> onWindowKey;
    std::function<void (bool isDown)> onWindowKeyState;

private:
    std::atomic<bool> scanning { false };
    mutable juce::CriticalSection statusLock;
    juce::String status;
    juce::StringArray failed;
    std::unique_ptr<juce::Thread> scanThread;
    std::map<std::string, juce::String> errors;
    // (NEW-039) one background-load path for effects (id = the slot) and instruments (id = kSynthAsyncBase + instrument)
    static constexpr int kSynthAsyncBase = 1 << 20;
    std::unique_ptr<juce::AudioPluginInstance> instanceFor (int id, const std::string& key, const juce::PluginDescription&,
                                                            double sampleRate, juce::String& err, bool& loading);
    std::map<int, std::unique_ptr<juce::AudioPluginInstance>> asyncReady;   // slot -> loaded in the background
    std::map<int, std::string> asyncPending;                                 // slot -> key being loaded
    // (PR-AUD-023) a background load finishes on the message thread, maybe after this host has gone or the slot has
    // asked for something else: completions check `alive` (false once the host is destroyed) and their generation
    std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>> (true);
    std::map<int, uint32_t> asyncGeneration;                                 // slot -> the newest request's number
public:
    uint32_t staleAsyncLoads = 0;   // (diagnostics, tests) completions dropped as stale or late
private:
    struct Window;
    void putAway (Window&);
    std::map<juce::AudioPluginInstance*, std::unique_ptr<Window>> windows;
    std::vector<Presenter*> presenters;
    uint64_t nextPresenterId = 1;
    Presenter* presenterById (uint64_t id) const;
    void windowCloseRequested (juce::Component* window);   // its close key (handled after the click, found by itself)
    void destroyWindow (std::map<juce::AudioPluginInstance*, std::unique_ptr<Window>>::iterator);
    std::unique_ptr<Effect> wrap (std::unique_ptr<juce::AudioPluginInstance>, const FxSlot&, double sampleRate);
    friend class ScanThread;
};
} // namespace prv
