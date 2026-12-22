// Paula's Revenge - (CP19 review s2) the render workers' lifecycle under AddressSanitizer / ThreadSanitizer: RenderJob with a probe
// plug-in that stalls inside its block until released. Run without arguments: every path must come out clean (a normal render, CANCEL
// while stuck, the panel letting go while stuck - kept, then destroyed once it ends, QuitWait). Run with "planted": the old way - the
// plug-in destroyed while the thread is still inside it - which the sanitizer must report (the control that shows the check can fail).
// Built and run by run.sh (Linux, local evidence; not part of CI).
#include "ui/RenderJob.h"
#include <cstdio>

using namespace prv;
using namespace prv::ui;

namespace
{
std::atomic<bool> gate { true };
std::atomic<int> entered { 0 };

struct StallFx : Effect
{
    std::vector<float> mem = std::vector<float> (4096, 0.0f);
    void prepare (double) override {}
    void reset() override {}
    void process (float* l, float* r, int n, const float*, double) override
    {
        entered.fetch_add (1);
        while (! gate.load()) juce::Thread::sleep (1);
        for (int i = 0; i < n; ++i) { mem[(size_t) i] += l[i]; l[i] *= 0.5f; r[i] *= 0.5f; }
    }
};

struct TestJob : RenderJob
{
    TestJob() : RenderJob ("TEST RENDER")
    {
        held.fx[0] = std::make_unique<StallFx>();
        held.names[0] = "STUCK FX";
    }
    std::vector<float> L = std::vector<float> (512, 0.25f), R = std::vector<float> (512, 0.25f);
    int blocks = 400;
    void render() override
    {
        HeldEffect e (held.fx[0].get(), &held.watch, 0);
        auto goOn = progressFn();
        for (int b = 0; b < blocks; ++b)
        {
            e.process (L.data(), R.data(), 512, nullptr, 120.0);
            if (! goOn ((double) b / blocks)) return;
        }
    }
};

bool waitFor (std::function<bool()> f, int ms)
{
    const double end = juce::Time::getMillisecondCounterHiRes() + ms;
    while (! f() && juce::Time::getMillisecondCounterHiRes() < end) juce::Thread::sleep (1);
    return f();
}

int fails = 0;
void expect (bool ok, const char* what) { std::printf ("  %s  %s\n", ok ? "PASS" : "FAIL", what); if (! ok) ++fails; }
}

int main (int argc, char** argv)
{
    juce::MessageManager::getInstance();   // (this thread is the message thread)
    RenderJob::stuckAfter = 0.2;
    const bool planted = argc > 1 && juce::String (argv[1]) == "planted";
    if (planted)
    {
        // the old way: the job's plug-in freed while its thread is inside a block (what a timed stop + teardown could do)
        gate = false; entered = 0;
        auto j = std::make_unique<TestJob>();
        j->go (false);
        waitFor ([] { return entered.load() > 0; }, 5000);
        j->held.fx.clear();   // <- freed under the thread
        gate = true;
        waitFor ([&] { return j->finished(); }, 5000);
        RenderJob::release (std::move (j));
        std::printf ("planted: done (the sanitizer should have reported a use after free above)\n");
        return 0;
    }
    // 1. a normal render
    gate = true;
    {
        auto j = std::make_unique<TestJob>();
        j->go (false);
        expect (waitFor ([&] { return j->finished(); }, 10000), "1 a normal render ends by itself");
        expect (RenderJob::release (std::move (j)) && RenderJob::live() == 0, "1 destroyed on the message thread after its thread ended");
    }
    // 2. CANCEL while the plug-in is stuck: stopping, named, then it ends once released - nothing freed under it
    gate = false; entered = 0;
    {
        auto j = std::make_unique<TestJob>();
        j->go (false);
        expect (waitFor ([] { return entered.load() > 0; }, 5000), "2 the thread is inside the probe");
        j->requestStop();
        juce::Thread::sleep (300);
        bool amber = false;
        expect (! j->finished() && j->footer ("TEST", amber).contains ("STUCK FX") && amber, "2 not stopped, the plug-in named");
        expect (RenderJob::busyText().contains ("HASN'T STOPPED"), "2 a new render refused, saying why");
        gate = true;
        expect (waitFor ([&] { return j->finished(); }, 5000), "2 released: it stops at its next block");
        expect (RenderJob::release (std::move (j)) && RenderJob::live() == 0, "2 then destroyed");
    }
    // 3. the panel letting go while it is stuck (the window closing): a bounded wait, then kept - never freed under it - and destroyed
    // once it ends
    gate = false; entered = 0;
    {
        auto j = std::make_unique<TestJob>();
        j->go (false);
        waitFor ([] { return entered.load() > 0; }, 5000);
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        const bool now = RenderJob::release (std::move (j), 100);
        const double took = juce::Time::getMillisecondCounterHiRes() - t0;
        expect (! now && took < 1000.0 && RenderJob::kept() == 1 && RenderJob::running() == 1, "3 let go while stuck: kept, the caller not held up");
        juce::Thread::sleep (200);
        gate = true;
        expect (waitFor ([] { return RenderJob::running() == 0; }, 5000), "3 released: its thread ends");
        RenderJob::collect();
        expect (RenderJob::kept() == 0 && RenderJob::live() == 0, "3 then destroyed by the keeper on the message thread");
    }
    // 4. quitting: waits, names a stuck plug-in, ForceNow only after that, QuitNow once it has stopped
    gate = false; entered = 0;
    {
        auto j = std::make_unique<TestJob>();
        j->go (false);
        waitFor ([] { return entered.load() > 0; }, 5000);
        QuitWait q; juce::String say, said;
        expect (q.request (say) == QuitWait::Step::Wait && j->stopAsked(), "4 quit: the render asked to stop, quit waits");
        waitFor ([&] { juce::String s; q.poll (s); if (s.isNotEmpty()) said = s; return q.forceOffered; }, 5000);
        juce::String s2;
        expect (said.contains ("STUCK FX") && q.request (s2) == QuitWait::Step::ForceNow, "4 a stuck plug-in named; quitting again: at once");
        gate = true;
        juce::String s3;
        expect (waitFor ([&] { return q.poll (s3) == QuitWait::Step::QuitNow; }, 5000), "4 released: quit goes ahead");
        RenderJob::release (std::move (j));
    }
    juce::DeletedAtShutdown::deleteAll();
    juce::MessageManager::deleteInstance();
    std::printf ("%s - %d failed\n", fails == 0 ? "ALL PASSED" : "FAILED", fails);
    return fails == 0 ? 0 : 1;
}
