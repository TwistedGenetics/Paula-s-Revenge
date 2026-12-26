#pragma once
// Paula's Revenge - (PW.7) the approved POLAR pages' shared layout: a heading line, rows of keys, tables, and the dialogue window
#include "PolarPaint.h"
#include "../Widgets.h"

namespace prv::ui::modern::polar
{
// a page: its margin, its heading line (29 high, keys from the right, each as wide as its words), then the rest
struct Page
{
    const Tokens& T; juce::Rectangle<int> r; juce::Rectangle<int> top;
    Page (const Tokens& t, juce::Rectangle<int> bounds, bool heading = true) : T (t), r (bounds.reduced (t.si (2), 0).withTrimmedTop (t.si (2)).withTrimmedBottom (t.si (1)))
    { if (heading) { top = r.removeFromTop (t.si (29)); r.removeFromTop (t.si (8)); } }
    void key (PixButton& b) { b.setBounds (b.isVisible() ? top.removeFromRight (std::min (top.getWidth(), keyW (T, b.getButtonText()))) : juce::Rectangle<int>()); if (b.isVisible()) top.removeFromRight (T.si (5)); }
    juce::Rectangle<float> title() const { return top.toFloat(); }
};
// keys in a line, each as wide as its words, on to another line when there is no more room; returns the height used
inline int flowKeys (juce::Rectangle<int>& area, const Tokens& T, std::initializer_list<PixButton*> keys, int h, bool take = true)
{
    int x = area.getX(), y = area.getY(); const int gap = T.si (4);
    for (auto* b : keys)
    {
        if (! b->isVisible()) { b->setBounds ({}); continue; }
        const int w = std::min (area.getWidth(), keyW (T, b->getButtonText()));
        if (x + w > area.getRight() && x > area.getX()) { x = area.getX(); y += h + gap; }
        b->setBounds (x, y, w, h); x += w + gap;
    }
    const int used = y + h - area.getY();
    if (take) area.removeFromTop (used);
    return used;
}
// keys side by side sharing the line evenly
inline void shareKeys (juce::Rectangle<int> row, const Tokens& T, std::vector<juce::Component*> keys)
{
    keys.erase (std::remove_if (keys.begin(), keys.end(), [] (auto* k) { return ! k->isVisible(); }), keys.end());
    const int n = (int) keys.size(), gap = T.si (4);
    for (int i = 0; i < n; ++i) { const int w = (row.getWidth() - gap * (n - 1 - i)) / (n - i); keys[(size_t) i]->setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap); }
}
inline void searchBox (juce::TextEditor& e, const Tokens& T, const juce::String& empty)
{
    e.setFont (T.label (css (14))); e.setTextToShowWhenEmpty (empty, col::of (0x8296a6)); e.applyFontToAllText (e.getFont());
    e.setColour (juce::TextEditor::backgroundColourId, col::input); e.setColour (juce::TextEditor::textColourId, T.text);
    e.setColour (juce::TextEditor::outlineColourId, col::inputEdge); e.setColour (juce::TextEditor::focusedOutlineColourId, col::focus);
    e.setColour (juce::CaretComponent::caretColourId, T.text); e.setJustification (juce::Justification::centredLeft); e.setIndents (T.si (9), 0);
}
// a table's heading line: the columns' names at their places (0..1 across the row)
struct Column { const char* name; float at; };
inline void tableHead (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& T, std::initializer_list<Column> cols)
{
    g.setColour (col::of (0x202b36)); g.fillRect (r);
    for (const auto& c : cols) paint::text (g, c.name, r.withTrimmedLeft (T.s (9) + r.getWidth() * c.at), T.label (css (11)), col::of (0x9fb4c4), juce::Justification::centredLeft);
}
inline void cell (juce::Graphics& g, juce::Rectangle<float> row, const Tokens& T, const juce::String& t, float from, float to, juce::Colour c)
{
    const auto a = row.withLeft (row.getX() + T.s (8) + row.getWidth() * from).withRight (row.getX() + row.getWidth() * to - T.s (6));
    g.setFont (T.label (css (13.5f))); g.setColour (c); g.drawText (t.replaceCharacter ((juce::juce_wchar) 7, 'b'), a, juce::Justification::centredLeft, true);
}
// a line of information in a box
inline void infoLine (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& T, const juce::String& t, juce::Colour c = col::of (0x9cc9db))
{ field (g, r, T); g.setFont (T.label (css (12))); g.setColour (c); g.drawText (t, r.reduced (T.s (9), 0), juce::Justification::centredLeft, true); }

// EFFECT COMMANDS, CHORD: the window over the darkened page
struct Dialog { juce::Rectangle<float> box, head, body, foot; };
inline Dialog dialog (juce::Rectangle<float> window, const Tokens& T)
{
    Dialog d; const float mx = std::max (T.s (10), std::min (T.s (33), window.getWidth() * 0.03f)), h = std::min (window.getHeight() - T.s (20), T.s (714));
    const float w = std::min (window.getWidth() - mx * 2, T.s (1560));
    d.box = juce::Rectangle<float> ((window.getWidth() - w) * 0.5f, std::min (T.s (113), (window.getHeight() - h) * 0.5f), w, h).toNearestInt().toFloat();
    auto r = d.box; d.head = r.removeFromTop (std::round (T.s (44))); d.foot = r.removeFromBottom (std::round (T.s (56))); d.body = r.reduced (T.s (12), T.s (12));
    return d;
}
inline void paintDialog (juce::Graphics& g, const Dialog& d, const Tokens& T, const juce::String& title, const juce::String& after, const juce::String& right, const juce::String& hint)
{
    g.fillAll (col::of (0x05080c).withAlpha (0.70f));
    g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (d.box.expanded (T.s (6)).translated (0, T.s (5)), T.s (9));
    g.setColour (col::of (0x1f2831)); g.fillRoundedRectangle (d.box, T.s (5));
    {
        juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (d.head.getSmallestIntegerContainer());
        g.setGradientFill (juce::ColourGradient (col::of (0x303b47), 0, d.head.getY(), col::of (0x202933), 0, d.head.getBottom(), false)); g.fillRoundedRectangle (d.box, T.s (5));
    }
    g.setColour (col::panelEdge); g.fillRect (d.head.withTop (d.head.getBottom() - 1.0f)); g.fillRect (d.foot.withHeight (1.0f));
    g.drawRoundedRectangle (d.box.reduced (0.5f), T.s (5), 1.0f);
    pageTitle (g, d.head.reduced (T.s (16), 0), T, title, after);
    paint::text (g, right, d.head.reduced (T.s (16), 0), T.mono (css (12)), col::of (0xb5c5d1), juce::Justification::centredRight);
    paint::text (g, hint, d.foot.reduced (T.s (13), 0), T.label (css (11.5f)), col::of (0xa7b7c5), juce::Justification::centredLeft);
}
inline void pane (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& T) { g.setColour (col::of (0x18202a)); g.fillRoundedRectangle (r, T.s (3)); g.setColour (col::of (0x3f4f5c)); g.drawRoundedRectangle (r.reduced (0.5f), T.s (3), 1.0f); }
} // namespace
