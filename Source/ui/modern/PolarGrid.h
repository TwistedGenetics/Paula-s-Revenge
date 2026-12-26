// Paula's Revenge - (PW.7) the approved POLAR pages are modules in rows that fill the page: each as wide as what it holds asks, all of a row
// the same height, its controls in lines spread across it, the dials all one size - as large as the room lets them be. This works that
// out; the pages put their own controls in the places it gives. No component, no state.
#pragma once
#include <vector>
#include "PolarPaint.h"

namespace prv::ui::modern::polar
{
struct ModuleSpec
{
    int cells = 0;            // knobs and the like
    float extra = 0.0f;       // a fixed band over them (keys, a list), pixels
    float graph = 0.0f;       // a picture over or beside them: the height it would like, pixels (0: none)
    float graphUnits = 2.6f;  // ... beside them: as wide as this many cells
    float minW = 0.0f;        // never narrower
};
struct ModulePlace { juce::Rectangle<float> box, graph, extra; std::vector<juce::Rectangle<float>> cells; };
struct GridPlan { float dial = 0.0f; bool fits = false; std::vector<ModulePlace> at; };

inline float cellH (float dial, const Tokens& t) { return t.s (dialArea (dial) + (dial >= 60.0f ? 60.0f : 47.0f)); }
inline float cellW (float dial, const Tokens& t) { return t.s (std::max (dialArea (dial) + 5.0f, 67.0f)); }

// smallest: the smallest dial that is still worth showing (reference pixels); under it the page says it doesn't fit
inline GridPlan planModules (juce::Rectangle<float> area, const std::vector<ModuleSpec>& mods, const Tokens& t, float gap, float smallest = 40.0f, float headH = 33.0f, int maxRows = 6)
{
    const int n = (int) mods.size();
    GridPlan best;
    if (n == 0 || area.getWidth() < 20 || area.getHeight() < 20) {   // (a page not laid out yet: every module and control still has a place, an empty one)
        best.fits = true; best.dial = smallest; best.at.resize ((size_t) n); for (int k = 0; k < n; ++k) best.at[(size_t) k].cells.resize ((size_t) std::max (0, mods[(size_t) k].cells));
        return best;
    }
    const float head = t.s (headH), foot = t.s (6), side = t.s (9), graphGap = t.s (7);
    struct Try { std::vector<int> first; std::vector<int> lines; std::vector<float> needH; bool beside = false; };
    Try pick; float pickDial = 0; float pickScore = 1e9f;
    auto beside = [&] (const ModuleSpec& m, bool b) { return m.graph > 0 && (b || m.cells == 0); };
    // (a module with its picture over its knobs keeps them in one line beside others that need two: its picture takes the height)
    auto ownLines = [&] (const ModuleSpec& m, int lines, bool b) { return m.cells <= 0 ? 0 : m.graph > 0 && ! beside (m, b) && m.cells <= 5 ? 1 : std::min (lines, m.cells); };
    auto units = [&] (const ModuleSpec& m, int lines, bool b) { const int own = std::max (1, ownLines (m, lines, b)); return (float) ((m.cells + own - 1) / own) + (beside (m, b) ? m.graphUnits : 0.0f); };
    std::vector<int> cut;
    auto consider = [&] (float d, bool side2, bool& any)
    {
        const float cw = cellW (d, t), ch = cellH (d, t);
        Try y; y.beside = side2; y.first = cut; float sum = gap * (float) (cut.size() - 1), aspect = 0; int most = 1;
        for (size_t r = 0; r < cut.size(); ++r)
        {
            const int a = cut[r], b = r + 1 < cut.size() ? cut[r + 1] : n;
            int lines = 1; bool ok = false;
            for (; lines <= 5; ++lines)
            {
                float w = gap * (float) (b - a - 1);
                for (int k = a; k < b; ++k) w += std::max (mods[(size_t) k].minW, units (mods[(size_t) k], lines, side2) * cw + side * 2);
                if (w <= area.getWidth()) { ok = true; break; }
            }
            if (! ok) return;
            float h = 0;
            for (int k = a; k < b; ++k)
            {
                const auto& m = mods[(size_t) k];
                const int own = ownLines (m, lines, side2);
                h = std::max (h, head + foot + m.extra + (float) own * ch + (m.graph > 0 && ! beside (m, side2) ? m.graph + graphGap : 0.0f) + (own == 0 && m.graph > 0 ? m.graph : 0.0f));
            }
            y.lines.push_back (lines); y.needH.push_back (h); sum += h; most = std::max (most, lines);
        }
        if (sum > area.getHeight()) return;
        any = true;
        const float rowH = (area.getHeight() - gap * (float) (cut.size() - 1)) / (float) cut.size();
        for (size_t r = 0; r < cut.size(); ++r) { const int a = cut[r], b = r + 1 < cut.size() ? cut[r + 1] : n; aspect += std::abs (std::log (area.getWidth() / (float) (b - a) / rowH) - std::log (3.2f)); }
        const float score = (float) (most - 1) * 1.6f + aspect / (float) cut.size() + (side2 ? 0.35f : 0.0f);
        if (score < pickScore) { pickScore = score; pick = y; pickDial = d; }
    };
    bool graphs = false; for (const auto& m : mods) graphs |= m.graph > 0;
    const float top = dialMax();
    for (float d = top; d >= smallest - 0.1f && pickDial == 0; d -= 4.0f)
        for (int b = 0; b < (graphs ? 2 : 1); ++b)
        {
            bool any = false;
            std::function<void (int, int)> go = [&] (int from, int left)
            {
                cut.push_back (from); consider (d, b == 1, any);
                if (left > 1) for (int k = from + 1; k < n; ++k) go (k, left - 1);
                cut.pop_back();
            };
            go (0, std::min (maxRows, n));
        }
    if (pickDial == 0)
    {
        // (nothing fits: the smallest dials, the rows closed up - the caller gives the page more room or splits it)
        pickDial = smallest; const int rows = std::min (n, std::max (1, (int) std::round (std::sqrt ((float) n * 1.2f))));
        for (int r = 0; r < rows; ++r) { pick.first.push_back (n * r / rows); }
        pick.beside = true;
        for (int r = 0; r < rows; ++r)
        {
            const int a = pick.first[(size_t) r], b = r + 1 < rows ? pick.first[(size_t) r + 1] : n; int lines = 1;
            for (; lines < 6; ++lines) { float w = gap * (float) (b - a - 1); for (int k = a; k < b; ++k) w += units (mods[(size_t) k], lines, true) * cellW (smallest, t) + side * 2; if (w <= area.getWidth()) break; }
            pick.lines.push_back (lines); pick.needH.push_back (1.0f);
        }
    }
    else best.fits = true;
    best.dial = pickDial; best.at.resize ((size_t) n);
    // the room left over: the rows and the modules share it
    float need = gap * (float) (pick.first.size() - 1); for (float h : pick.needH) need += h;
    const float spare = std::max (0.0f, area.getHeight() - need) / (float) pick.first.size();
    const float scale = best.fits ? 1.0f : (area.getHeight() - gap * (float) (pick.first.size() - 1)) / std::max (1.0f, need - gap * (float) (pick.first.size() - 1));
    float yy = area.getY();
    for (size_t r = 0; r < pick.first.size(); ++r)
    {
        const int a = pick.first[r], b = r + 1 < pick.first.size() ? pick.first[r + 1] : n, lines = pick.lines[r];
        const float h = r + 1 == pick.first.size() ? area.getBottom() - yy : best.fits ? pick.needH[r] + spare : pick.needH[r] * scale;
        float all = 0; std::vector<float> want;
        for (int k = a; k < b; ++k) { want.push_back (std::max (mods[(size_t) k].minW, units (mods[(size_t) k], lines, pick.beside) * cellW (pickDial, t) + side * 2)); all += want.back(); }
        const float room = area.getWidth() - gap * (float) (b - a - 1);
        float xx = area.getX();
        for (int k = a; k < b; ++k)
        {
            const auto& m = mods[(size_t) k]; auto& p = best.at[(size_t) k];
            const float w = k + 1 == b ? area.getRight() - xx : want[(size_t) (k - a)] * room / all;
            p.box = { std::round (xx), std::round (yy), std::round (xx + w) - std::round (xx), std::round (yy + h) - std::round (yy) }; xx += w + gap;
            auto in = p.box.withTrimmedTop (head).withTrimmedBottom (foot).reduced (side, 0);
            if (m.graph > 0 && beside (m, pick.beside)) { p.graph = m.cells == 0 ? in : in.removeFromLeft (in.getWidth() * m.graphUnits / units (m, lines, true)); if (m.cells > 0) in.removeFromLeft (graphGap); }
            if (m.extra > 0) p.extra = in.removeFromTop (m.extra);
            const int own = ownLines (m, lines, pick.beside);
            if (m.graph > 0 && ! beside (m, pick.beside)) { p.graph = in.removeFromTop (std::max (m.graph, in.getHeight() - graphGap - (float) own * cellH (pickDial, t) * 1.12f)); in.removeFromTop (graphGap); }
            for (int c = 0, line = 0; line < own; ++line)
            {
                const int left = m.cells - c, across = (left + (own - line) - 1) / (own - line);
                const float lh = in.getHeight() / (float) own, cw = in.getWidth() / (float) across;
                for (int i = 0; i < across; ++i, ++c) {   // (whole pixels, each cell ending where the next begins)
                    const float x0 = std::round (in.getX() + cw * (float) i), x1 = std::round (in.getX() + cw * (float) (i + 1)), y0 = std::round (in.getY() + lh * (float) line), y1 = std::round (in.getY() + lh * (float) (line + 1));
                    p.cells.push_back ({ x0, y0, x1 - x0, y1 - y0 });
                }
            }
        }
        yy += h + gap;
    }
    return best;
}
}
