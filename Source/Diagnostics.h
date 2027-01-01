// Paula's Revenge - DIAGNOSTICS: a log of what could make the sound drop out, to send in.
//
// The audio thread times every block it plays against the time it has for it (the block's
// length) and how long it waited for the song (the lock the pages take to change it); slow
// ones go into a small FIFO (never a wait, never a file on the audio thread). The window's
// timer moves them into the log with the rest: the audio device (and the driver's own
// dropout count, where it gives one), stalls of the window, saves and loads, the radio
// running dry, plug-ins that wouldn't load. Help > Save Diagnostics Report... writes the lot
// to a text file on the desktop.
#pragma once

#include "DropoutLedger.h"
#include <JuceHeader.h>
#include <atomic>
#include <mutex>
#include <vector>

namespace prv
{
class Diagnostics
{
public:
    static Diagnostics& get();

    // ---- the audio thread
    // one block: how long it took, how long it had, how long it waited for the lock (ms)
    void audioBlock (double tookMs, double budgetMs, double lockWaitMs);

    // ---- the message thread
    void log (const juce::String& line);                     // a line in the log (time-stamped)
    void activity (const juce::String& what) { doing = what; doingSince = juce::Time::getMillisecondCounterHiRes(); }
    void tick();                                              // the window's timer: drains, summarises, watches stalls
    std::atomic<int> audioStarts { 0 };                       // (any thread) how often the audio was started: PaulaProcessor::prepareToPlay
    void deviceChanged();                                     // the system or the app said so: logged, with whether the audio really stopped and started
    std::function<int()> xruns;                               // the driver's dropout count (-1 = it doesn't say)
    std::function<juce::String()> describeAudio;              // the device, its rate and buffer
    std::function<juce::String()> describeSong;               // what the song holds (samples, plug-ins)
    std::function<juce::String()> describeRadio;              // the radio, if it's playing
    std::function<juce::String()> latencyWarning;             // (PR-AUD-008) "" or what delay compensation had to clamp

    juce::File logFile() const;
    juce::File folder() const;
    juce::String report();                                    // everything, for the report file
    juce::File saveReport (juce::File into = {});             // on the desktop, or in the folder set for reports; returns the file

    // the counts so far (this session)
    // (PR-AUD-001 / PR-QA-002) every wait the audio thread had for the song's lock, by length (not only the long ones),
    // and what held it: each withLock longer than kHoldReportMs is recorded with where it was called from
    static constexpr int kWaitBuckets = 8;                    // < 0.01, 0.05, 0.1, 0.25, 0.5, 1, 5 ms, and longer
    static constexpr double kWaitEdges[kWaitBuckets - 1] { 0.01, 0.05, 0.1, 0.25, 0.5, 1.0, 5.0 };
    int64_t waitCount (int bucket) const { return bucket >= 0 && bucket < kWaitBuckets ? waitHist[bucket].load() : 0; }
    static constexpr double kHoldReportMs = 0.5;
    void lockHeld (const char* file, int line, double ms);    // (any thread but the audio thread)
    struct Holder { const char* file = nullptr; int line = 0; int64_t count = 0; double maxMs = 0, totalMs = 0; };
    std::vector<Holder> holders() const;                     // the long holders, longest first

    struct Counts { int64_t blocks = 0, overruns = 0, close = 0, lockWaits = 0, stalls = 0, xruns = 0, xrunsNear = 0, deviceChanges = 0, deviceRestarts = 0; double maxLoad = 0, avgLoad = 0, maxLockMs = 0; };
    Counts counts() const;
    void resetCounts();

private:
    Diagnostics();
    struct Event { double at, took, budget, lock; };
    static constexpr int kEvents = 256;
    Event events[kEvents];
    juce::AbstractFifo fifo { kEvents };
    std::atomic<int64_t> blocks { 0 }, overruns { 0 }, close { 0 }, lockWaits { 0 }, lost { 0 };
    std::atomic<float> maxLoad { 0 }, avgLoad { 0 }, maxLock { 0 };
    std::atomic<int64_t> waitHist[kWaitBuckets] {};
    static constexpr int kHolders = 64;
    Holder holderTable[kHolders];
    mutable std::mutex holderLock;
    int64_t stalls = 0; DropoutLedger drops; int startsSeen = 0;
    double lastTick = 0, lastSummary = 0, doingSince = 0;
    juce::String doing, latencyShown;
    juce::StringArray recent;                                 // the last lines (for the report)
    juce::CriticalSection cs;
    int64_t summaryBlocks = 0, summaryOverruns = 0;
    void write (const juce::String& line);
};

// the build's pre-release label ("" on main, "beta.2" on a beta branch): CMake's PRV_BUILD_LABEL
juce::String buildLabel();
} // namespace prv
