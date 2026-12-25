// Paula's Revenge - (CP19 review s2) the render workers' lifecycle, shared by BOUNCE, RESAMPLE, the highlighted notes' bounce and
// RENDER WAV's range export.
//
// A render thread is never killed. CANCEL (or the app quitting) asks it to stop, and it stops at its next block. Everything it
// touches - the song copy, the hosted plug-in instances it plays, its buffers and result - belongs to its RenderJob, and a RenderJob
// is destroyed only on the message thread and only once its thread has ended by itself. A panel that goes while its render still
// runs (the window closing) waits a moment for it to stop; one that hasn't stopped by then is handed to the keeper here, which
// keeps it - never freed under the thread - and destroys it on the message thread when the thread ends.
//
// A plug-in that never comes back from a block (hung inside the plug-in's own code): no in-process host can recover it safely
// (that needs plug-ins in a separate process, which this app doesn't have). So the app says which plug-in isn't responding, keeps
// its render's copy alive, starts no other render until it ends, and quitting waits for it - after saying so, a second quit ends
// the process at once with the song saved first (QuitWait below). Nothing here ever claims a render stopped before it has.
#pragma once
#include <JuceHeader.h>
#include "RenderPlugins.h"

namespace prv::ui
{
struct RenderJob : private juce::Thread
{
    explicit RenderJob (const juce::String& what);   // what: BOUNCE, RESAMPLE, RANGE EXPORT - for the messages
    ~RenderJob() override;                           // message thread; only once finished() (asserted) - joins, then its plug-ins go

    // message thread
    void go (bool thisThread);
    void requestStop();                  // stop at the next block; nothing it makes is taken in
    bool finished() const { return done.load(); }   // its work is over (the thread is leaving)
    bool stopAsked() const { return stop.load(); }
    bool cancelled = false;              // CANCEL pressed or the app quitting: whatever the thread got to, nothing is taken in
    double secondsSinceStopAsked() const;
    double stuckSeconds() const;         // how long the thread has been inside one hosted plug-in call (0: not in one)
    juce::String stuckIn() const;        // that plug-in's name
    juce::String what;

    HeldPlugins held2;                   // (PW-WP3: a second render of the same job - the stems after the mixdown - with instances of its own)
    HeldPlugins held;                    // the hosted instances it plays: made and prepared on the message thread, destroyed with the job
    std::shared_ptr<std::atomic<bool>> gate;   // (tests: while set, the thread waits at its start)
    std::atomic<double> prog { 0.0 };
    std::atomic<bool> offMessageThread { false };
    std::function<bool (double)> progressFn() { return [this] (double p) { prog.store (p); return ! stop.load(); }; }

    // every render in the app (message thread)
    static int live();                   // made and not yet destroyed - running, ended but not taken in, or kept
    static int running();                // threads not yet ended
    static int kept();                   // handed to the keeper
    static void cancelAll();
    static double longestStuck (juce::String& who);
    static juce::String busyText();      // why a new render can't start now ("" when it can)
    static bool release (std::unique_ptr<RenderJob> j, int waitMs = 250);   // a job its panel lets go: stop asked unless it has ended;
                                                                            // destroyed now (true) if it ends within waitMs, else kept until it does
    static void collect();               // destroy the kept ones that have ended
    static double stuckAfter;            // seconds in one call before a plug-in counts as not responding (tests: shorter)
    static double slowAfter;             // ...and before a render says it is waiting on one

    // a panel showing this render: its footer (short - stopping, or which plug-in isn't responding: amber) and, while a plug-in
    // isn't responding or keeps it waiting, the full explanation as a few lines for the panel's big box ("" / none while all is well)
    juce::String footer (const juce::String& noun, bool& amber) const;
    juce::StringArray detail (const juce::String& noun) const;

protected:
    virtual void render() = 0;           // the render itself, on the thread; checks stop through progressFn()
    std::atomic<bool> stop { false };

private:
    void run() override;
    std::atomic<bool> done { false };
    double stopAt = 0.0;
};

// the app asked to quit (Cmd+Q, the window's close button) - the steps, kept apart from the app so they can be tested
struct QuitWait
{
    enum class Step { QuitNow, Wait, ForceNow };
    Step request (juce::String& say);    // the user asked; ForceNow only after poll() has said a plug-in isn't responding
    Step poll (juce::String& say);       // every 100 ms while waiting: QuitNow once every render has stopped
    bool waiting = false, forceOffered = false;
};
} // namespace prv::ui
