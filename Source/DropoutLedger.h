// Paula's Revenge - (PW.19 review, s4; PR-AUD-001) the audio driver's own dropout count, and how many of it came round a change of the audio device. Nothing is left out of the
// total: a dropout at a device change is a gap too, but it is the device stopping and starting, not the app being late. Plain C++, unit tested (Tests/Pw19Test.cpp)
#pragma once
#include <cstdint>
#include <deque>

namespace prv
{
struct DropoutLedger
{
    static constexpr double kNearMs = 2000.0;   // round a change: up to this long before it or after it
    int64_t total = 0, near = 0, changes = 0, restarts = 0;
    // the driver's count as it is now (-1: it doesn't say). It starts from 0 again each time the device is started: then all of it is new. Returns how many are new
    int count (int n, double now)
    {
        if (n < 0) { seen = -1; return 0; } int fresh = 0; if (seen >= 0) fresh = n >= seen ? n - seen : n; else if (everSeen) fresh = n; seen = n; everSeen = true; if (fresh == 0) return 0;
        total += fresh; if (lastChange >= 0 && now - lastChange <= kNearMs) near += fresh; else waiting.push_back ({ now, fresh }); while (! waiting.empty() && now - waiting.front().at > kNearMs) waiting.pop_front(); return fresh;
    }
    void device (bool restarted, double now) { ++changes; restarts += restarted; lastChange = now; for (const auto& w : waiting) if (now - w.at <= kNearMs) near += w.n; waiting.clear(); }
    void reset() { total = near = changes = restarts = 0; waiting.clear(); }
private:
    struct W { double at; int n; }; std::deque<W> waiting; int seen = -1; bool everSeen = false; double lastChange = -1;
};
} // namespace prv
