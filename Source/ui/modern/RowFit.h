// Paula's Revenge - which keys of a row fit, and which go into its MORE (from the approved main page, GUI stage UI-1)
#pragma once
#include "ModernTheme.h"
#include <vector>

namespace prv::ui::modern
{
// one row of keys: each with its width at scale 1 and its priority (lower goes into the overflow first)
struct RowItem { juce::String text; float width; int priority; bool on = false; KeyKind kind = KeyKind::Normal; };
struct RowFit { std::vector<int> shown; std::vector<int> overflow; };
// which keys fit `available` pixels (at `scale`, with `gap`), keeping order; the rest go to the overflow
inline RowFit fitRow (const std::vector<RowItem>& items, float available, float scale, float gap, float overflowWidth)
{
    RowFit fit;
    std::vector<bool> keep (items.size(), true);
    auto width = [&]
    {
        float w = 0; int n = 0; bool over = false;
        for (size_t i = 0; i < items.size(); ++i) if (keep[i]) { w += items[i].width * scale; ++n; } else over = true;
        if (over) { w += overflowWidth * scale; ++n; }
        return w + gap * (float) std::max (0, n - 1);
    };
    while (width() > available)
    {
        int worst = -1;
        for (size_t i = 0; i < items.size(); ++i)
            if (keep[i] && (worst < 0 || items[i].priority < items[(size_t) worst].priority)) worst = (int) i;
        if (worst < 0 || items[(size_t) worst].priority >= 100) break;   // (priority 100: never moved)
        keep[(size_t) worst] = false;
    }
    for (size_t i = 0; i < items.size(); ++i) (keep[i] ? fit.shown : fit.overflow).push_back ((int) i);
    return fit;
}
} // namespace prv::ui::modern
