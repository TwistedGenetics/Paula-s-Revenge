// Paula's Revenge - autosave and crash recovery (the standalone app)
//
// While the app runs, a copy of the song goes to the app's own folder every couple of minutes
// when something changed (written in the background, so the music doesn't stutter). A marker
// says "running"; a clean quit removes it. If the app finds the marker at the next start, it
// didn't quit cleanly (a crash, a plug-in taking it down, power), and offers the autosave back.
//
// (NEW-011) A write that fails is tried again - after 10 s, 30 s, 60 s, then at the normal interval - for as long as the
// changes aren't safe, one write at a time; after two failures in a row the status line says so, with the reason, and
// says when it works again. (NEW-013) The marker holds when its session started, and each autosave says which session
// wrote it, so an autosave from an earlier session is labelled as one. Nothing here runs on the audio thread: tick()
// and recovery are the message thread's, the write is the worker thread's.
#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SongFile.h"
#include "AutosaveFile.h"
#include "Diagnostics.h"
#include <mutex>

namespace prv
{
class Autosave
{
public:
    // (Private Beta 2: coexistence) a labelled build keeps its autosaves and its crash flag in its own folder, so two betas
    // installed side by side never rotate out or answer for each other's recovery copies. An unlabelled build (main) and
    // Private Beta 1 (built before this) use the folder itself.
    static juce::File folderFor (const juce::String& label)
    {
        auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                        .getChildFile ("Paula's Revenge").getChildFile ("Autosave");
        return label.isEmpty() ? base : base.getChildFile (juce::File::createLegalFileName (label));
    }
    static juce::File folder() { return folderFor (buildLabel()); }

    explicit Autosave (PaulaProcessor& p, juce::File where = folder()) : proc (p), dir (where) {}
    ~Autosave() { waitForIt(); }

    juce::File songFile() const    { return dir.getChildFile ("autosave.prv"); }
    juce::File runningFile() const { return dir.getChildFile ("running.flag"); }

    int intervalSeconds = 120;
    bool hold = false;   // (message thread) no writes while the crash-recovery question is open
    // (Beta 3.1, PF-019) AUTOSAVE ON / OFF, the user's choice. Off: no copies are written. The session flag, the copies
    // already there and the recovery question at the next start are untouched - crash recovery works as before with
    // whatever was last written.
    bool enabled = true;
    static constexpr int kRetrySeconds[] = { 10, 30, 60 };   // then intervalSeconds
    static constexpr int kReportAfter = 2;                     // failures in a row before the status line says so
    std::function<double()> clockMs = [] { return juce::Time::getMillisecondCounterHiRes(); };   // (tests move time on)

    // the start of a session: was the last one cut short (with an autosave to offer)?
    bool startSession()
    {
        dir.createDirectory();
        crashedSession = runningFile().existsAsFile() ? runningFile().loadFileAsString().trim() : juce::String();
        const bool crashed = runningFile().existsAsFile() && ! recoveryCandidates (dir, crashedSession).empty();
        session = juce::Time::getCurrentTime().toISO8601 (true);
        runningFile().replaceWithText (session);
        savedId = proc.history.changeId();
        lastSave = clockMs();
        return crashed;
    }
    // a clean quit: the autosave stays (as a spare) but won't be offered
    void endSession() { waitForIt(); runningFile().deleteFile(); }

    // what can be recovered, newest first (the spare after it), each labelled - the earlier-session ones too
    std::vector<RecoveryCandidate> candidates() const { return recoveryCandidates (dir, crashedSession); }
    juce::String sessionStamp() const { return session; }

    // every timer tick (message thread): takes the last write's result, then saves when something changed and the time
    // has come - or retries a failed write when its retry time has come (or now, if forced)
    bool tick (bool force = false)
    {
        collect();
        const auto id = proc.history.changeId();
        const double now = clockMs();
        if (busy.load() || ((hold || ! enabled) && ! force) || (id == savedId && ! force)) return false;
        if (! force)
        {
            if (failures > 0 ? now < nextTry : now - lastSave < intervalSeconds * 1000.0) return false;
        }
        lastSave = now;
        writingId = id;
        // a copy of the song (fast) here; packing and writing it in the background
        proc.capturePluginStates();
        // (the message thread is the only one that changes the song, so the copy needs no lock:
        // the audio never waits for it, however big the samples are)
        auto copy = std::make_shared<Song> (proc.song);
        const juce::String from = proc.editorState.currentFile;
        if (worker.joinable()) worker.join();
        busy = true;
        worker = std::thread ([this, copy, from, where = dir, stamp = session]
        {
            AutosaveStep step = AutosaveStep::None;
            const bool ok = writeAutosave (*copy, from, where, stamp, &step);
            {
                const std::lock_guard<std::mutex> g (resultLock);   // (worker and message thread only)
                result = ok ? 1 : 2; failedStep = step;
            }
            if (ok) ++saves; else ++failed;
            busy = false;
        });
        return true;
    }
    void waitForIt() { if (worker.joinable()) worker.join(); collect(); }
    int savesMade() const { return saves.load(); }
    int savesFailed() const { return failed.load(); }   // (PR-SW-004) failed writes (diagnostics)
    int failuresInARow() const { return failures; }
    double nextRetryMs() const { return nextTry; }
    bool changesSafe() const { return proc.history.changeId() == savedId; }
    // a message for the status line, once each: "AUTOSAVE FAILED: <why> - TRYING AGAIN" / "AUTOSAVE WORKING AGAIN"
    juce::String takeStatus() { auto s = status; status.clear(); return s; }

private:
    void collect()
    {
        int r; AutosaveStep step;
        {
            const std::lock_guard<std::mutex> g (resultLock);
            r = result; step = failedStep; result = 0;
        }
        if (r == 1)
        {
            savedId = writingId;
            if (failures >= kReportAfter) status = "AUTOSAVE WORKING AGAIN";
            failures = 0;
        }
        else if (r == 2)
        {
            ++failures;
            const int wait = failures <= 3 ? kRetrySeconds[failures - 1] : intervalSeconds;
            nextTry = clockMs() + wait * 1000.0;
            if (failures >= kReportAfter)
                status = juce::String ("AUTOSAVE FAILED: ") + autosaveStepText (step) + " - TRYING AGAIN IN " + juce::String (wait) + " S";
        }
    }

    PaulaProcessor& proc;
    juce::File dir;
    juce::String session, crashedSession, status;
    uint64_t savedId = 0, writingId = 0;
    double lastSave = 0, nextTry = 0;
    int failures = 0;
    std::thread worker;
    std::atomic<bool> busy { false };
    std::atomic<int> saves { 0 }, failed { 0 };
    std::mutex resultLock;
    int result = 0;
    AutosaveStep failedStep = AutosaveStep::None;
};
} // namespace prv
