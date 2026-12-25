// Paula's Revenge - (CP19 review s2) the render workers' lifecycle - see RenderJob.h
#include "RenderJob.h"

namespace prv::ui
{
namespace
{
    std::vector<RenderJob*>& registry() { static std::vector<RenderJob*> all; return all; }   // (message thread only)

    // the jobs whose panels let go of them before their threads ended: kept here - never freed under a running thread - and
    // destroyed on the message thread once they have ended
    struct Keeper : private juce::Timer, public juce::DeletedAtShutdown
    {
        std::vector<std::unique_ptr<RenderJob>> jobs;
        ~Keeper() override
        {
            stopTimer();
            // (the app's shutdown collects these before the processor goes and quits only when every render has stopped - see
            // StandaloneApp. One still running here would be a thread in a plug-in: it is left alone, never freed under it)
            for (auto& j : jobs)
                if (j != nullptr && ! j->finished()) { juce::Logger::writeToLog ("PRV: a render thread still running at shutdown - left alone"); j.release(); }
            jobs.clear();
            clearSingletonInstance();
        }
        void collect()
        {
            for (auto& j : jobs) if (j != nullptr && j->finished()) j.reset();
            jobs.erase (std::remove (jobs.begin(), jobs.end(), nullptr), jobs.end());
            if (jobs.empty()) stopTimer();
        }
        void keep (std::unique_ptr<RenderJob> j) { jobs.push_back (std::move (j)); startTimer (50); }
        void timerCallback() override { collect(); }
        JUCE_DECLARE_SINGLETON_INLINE (Keeper, false)
    };
}

double RenderJob::stuckAfter = 2.0;
double RenderJob::slowAfter = 5.0;

RenderJob::RenderJob (const juce::String& w) : juce::Thread ("PRV " + w), what (w)
{
    JUCE_ASSERT_MESSAGE_THREAD
    registry().push_back (this);
}

RenderJob::~RenderJob()
{
    // (CP19 review s2) never a timed stop: a thread is never killed. Every path here comes after finished() - its work is over and
    // the thread is only leaving - so this wait is the few microseconds it takes to go. The plug-ins in `held` go after, here, on
    // the message thread
    jassert (finished());
    waitForThreadToExit (-1);
    auto& all = registry();
    all.erase (std::remove (all.begin(), all.end(), this), all.end());
}

void RenderJob::go (bool thisThread)
{
    if (thisThread) { run(); return; }
    startThread();
}

void RenderJob::run()
{
    offMessageThread.store (! juce::MessageManager::existsAndIsCurrentThread());
    while (gate != nullptr && gate->load() && ! stop.load()) juce::Thread::sleep (1);
    if (! stop.load()) render();
    done.store (true);   // (the last thing this object's thread does with it)
}

void RenderJob::requestStop()
{
    if (! stop.load()) stopAt = juce::Time::getMillisecondCounterHiRes();
    cancelled = true;
    stop.store (true);
}

double RenderJob::secondsSinceStopAsked() const
{
    return stop.load() && stopAt > 0.0 ? (juce::Time::getMillisecondCounterHiRes() - stopAt) / 1000.0 : 0.0;
}

double RenderJob::stuckSeconds() const
{
    const auto& h = held.watch.inside.load() < 0 ? held2 : held;
    if (finished() || h.watch.inside.load() < 0) return 0.0;
    return std::max (0.0, (juce::Time::getMillisecondCounterHiRes() - h.watch.since.load()) / 1000.0);
}

juce::String RenderJob::stuckIn() const
{
    const auto& h = held.watch.inside.load() < 0 ? held2 : held;
    const int id = h.watch.inside.load();
    const auto it = h.names.find (id);
    return it != h.names.end() && it->second.isNotEmpty() ? it->second : juce::String ("A PLUG-IN");
}

static juce::String nothingFrom (const juce::String& noun) { return noun == "EXPORT" ? "NOTHING WILL BE LEFT WRITTEN" : "NOTHING WILL BE MADE"; }

juce::String RenderJob::footer (const juce::String& noun, bool& amber) const
{
    const double stuck = stuckSeconds();
    const juce::String secs = juce::String ((int) stuck) + " S";
    amber = false;
    if (stopAsked())
    {
        if (stuck >= stuckAfter) { amber = true; return "NOT STOPPED: " + stuckIn() + " ISN'T RESPONDING (" + secs + ")"; }
        return "STOPPING THE " + noun + " - " + nothingFrom (noun);
    }
    if (stuck >= slowAfter) { amber = true; return "WAITING ON " + stuckIn() + " (" + secs + " IN ONE BLOCK)"; }
    return {};
}

juce::StringArray RenderJob::detail (const juce::String& noun) const
{
    const double stuck = stuckSeconds();
    const juce::String secs = juce::String ((int) stuck) + " S";
    juce::StringArray out;
    if (stopAsked() && stuck >= stuckAfter)
    {
        out.add ("NOT STOPPED: " + stuckIn() + " ISN'T RESPONDING - IT HAS BEEN IN ONE BLOCK FOR " + secs);
        out.add (nothingFrom (noun) + ". NO OTHER RENDER STARTS UNTIL IT STOPS");
        out.add ("YOU CAN CLOSE THIS AND SAVE YOUR SONG. IF IT NEVER STOPS, QUIT AND OPEN THE APP AGAIN");
    }
    else if (! stopAsked() && stuck >= slowAfter)
    {
        out.add ("THE " + noun + " IS WAITING ON " + stuckIn() + " - " + secs + " IN ONE BLOCK SO FAR");
        out.add (noun == "EXPORT" ? "WAIT FOR IT, OR CANCEL (NOTHING IS LEFT WRITTEN)" : "WAIT FOR IT, OR CANCEL (NOTHING IS MADE)");
    }
    return out;
}

int RenderJob::live() { return (int) registry().size(); }

int RenderJob::running()
{
    int n = 0;
    for (auto* j : registry()) n += j->finished() ? 0 : 1;
    return n;
}

int RenderJob::kept() { auto* k = Keeper::getInstanceWithoutCreating(); return k != nullptr ? (int) k->jobs.size() : 0; }

void RenderJob::cancelAll() { for (auto* j : registry()) j->requestStop(); }

double RenderJob::longestStuck (juce::String& who)
{
    double most = 0.0;
    for (auto* j : registry())
        if (const double s = j->stuckSeconds(); s > most) { most = s; who = j->stuckIn(); }
    return most;
}

juce::String RenderJob::busyText()
{
    for (auto* j : registry())
    {
        if (j->finished()) continue;
        if (j->stopAsked() && j->stuckSeconds() >= stuckAfter)
            return "THE LAST " + j->what + " HASN'T STOPPED: " + j->stuckIn() + " ISN'T RESPONDING - NO NEW RENDER UNTIL IT STOPS (SAVE YOUR SONG; IF IT NEVER STOPS, QUIT AND OPEN THE APP AGAIN)";
        return j->stopAsked() ? "THE LAST " + j->what + " IS STILL STOPPING - TRY AGAIN IN A MOMENT"
                              : "A " + j->what + " IS RENDERING - WAIT FOR IT OR CANCEL IT FIRST";
    }
    return registry().empty() ? juce::String() : juce::String ("THE LAST RENDER IS BEING CLEARED UP - TRY AGAIN IN A MOMENT");
}

bool RenderJob::release (std::unique_ptr<RenderJob> j, int waitMs)
{
    if (j == nullptr) return true;
    JUCE_ASSERT_MESSAGE_THREAD
    if (! j->finished())
    {
        j->requestStop();
        // a render that is only between blocks stops within one: a short wait here lets it go at once (the window closing, the
        // tests). Bounded - a plug-in that doesn't come back is never waited on
        const double until = juce::Time::getMillisecondCounterHiRes() + waitMs;
        while (! j->finished() && juce::Time::getMillisecondCounterHiRes() < until) juce::Thread::sleep (1);
    }
    if (j->finished()) { j.reset(); return true; }
    juce::Logger::writeToLog ("PRV: a " + j->what + " thread hasn't stopped (" + j->stuckIn() + ") - kept until it does");
    Keeper::getInstance()->keep (std::move (j));
    return false;
}

void RenderJob::collect()
{
    if (auto* k = Keeper::getInstanceWithoutCreating()) k->collect();
}

QuitWait::Step QuitWait::request (juce::String& say)
{
    if (RenderJob::running() == 0) { waiting = false; return Step::QuitNow; }
    if (forceOffered) return Step::ForceNow;
    if (! waiting)
    {
        waiting = true;
        RenderJob::cancelAll();
        say = "QUITTING: STOPPING THE RENDER FIRST (NOTHING IT WAS MAKING IS KEPT)";
    }
    else say = "STILL STOPPING THE RENDER - THE APP QUITS AS SOON AS IT HAS";
    return Step::Wait;
}

QuitWait::Step QuitWait::poll (juce::String& say)
{
    if (RenderJob::running() == 0) { waiting = false; return Step::QuitNow; }
    RenderJob::cancelAll();   // (one started meanwhile is stopped too)
    juce::String who;
    if (! forceOffered && RenderJob::longestStuck (who) >= RenderJob::stuckAfter)
    {
        forceOffered = true;
        say = "QUIT IS WAITING: " + who + " ISN'T RESPONDING IN THE RENDER. QUIT AGAIN TO QUIT NOW - THE SONG IS SAVED FIRST, THAT PLUG-IN ISN'T CLOSED PROPERLY";
    }
    return Step::Wait;
}
} // namespace prv::ui
