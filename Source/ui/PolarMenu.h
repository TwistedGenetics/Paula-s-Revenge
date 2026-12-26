#pragma once
// Paula's Revenge - (PW.7) POLAR's menus in the approved look: a panel, small blue headings, each command a key - lit when it is on
#include "modern/PolarPaint.h"
#include "PixelFont.h"

namespace prv::ui
{
struct PolarMenuLook final : juce::LookAndFeel_V4
{
    PolarMenuLook() { setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1d2630)); }
    static float u (float v) { return modern::live().s (v); }
    juce::Font getPopupMenuFont() override { return modern::live().label (modern::polar::css (13.5f)); }
    int getPopupMenuBorderSize() override { return juce::roundToInt (u (8)); }
    void getIdealPopupMenuItemSize (const juce::String& text, bool separator, int, int& w, int& h) override
    {
        if (separator) { w = 50; h = juce::roundToInt (u (5)); return; }
        h = juce::roundToInt (u (29)); w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (getPopupMenuFont(), text) + u (62));
    }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        const auto& T = modern::live(); const juce::Rectangle<float> r (0, 0, (float) w, (float) h);
        g.fillAll (juce::Colour (0xff1b222b)); g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a333f), 0, 0, juce::Colour (0xff1c242d), 0, (float) h, false)); g.fillRect (r);
        g.setColour (modern::polar::col::of (0x49c4e4)); g.drawRect (r, std::max (1.0f, T.s (1)));
    }
    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& a, const juce::String& name) override
    {
        g.setFont (modern::live().label (modern::polar::css (11.5f))); g.setColour (modern::polar::col::of (0x6ad4f5));
        g.drawText (name.toUpperCase(), a.toFloat().reduced (u (10), 0).withTrimmedTop (u (3)), juce::Justification::centredLeft, true);
    }
    void drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& a, bool separator, bool active, bool over, bool ticked, bool sub, const juce::String& text, const juce::String& keys, const juce::Drawable*, const juce::Colour*) override
    {
        const auto& T = modern::live(); if (separator) return;
        const auto r = a.toFloat().reduced (u (9), u (1.5f)); modern::State st; st.enabled = active; st.hover = over && active;
        modern::paint::key (g, r, T, {}, ticked, modern::KeyKind::Normal, st, 0);
        auto in = r.reduced (u (9), 0); const auto ink = ! active ? T.disabledText : ticked || over ? modern::polar::col::of (0xdff7ff) : T.text;
        if (sub) { const auto c = in.removeFromRight (u (10)).getCentre(); juce::Path p; const float q = u (3.4f); p.addTriangle (c.x - q * 0.6f, c.y - q, c.x - q * 0.6f, c.y + q, c.x + q * 0.8f, c.y); g.setColour (ink); g.fillPath (p); }
        if (keys.isNotEmpty()) { const auto f = T.label (modern::polar::css (11.5f)); g.setFont (f); g.setColour (modern::polar::col::of (active ? 0x9fb4c4 : 0x5b6c7a)); g.drawText (keys, in, juce::Justification::centredRight, false); in.removeFromRight (juce::GlyphArrangement::getStringWidth (f, keys) + u (8)); }
        g.setFont (getPopupMenuFont()); g.setColour (ink); g.drawText (text, in, juce::Justification::centredLeft, true);
    }
};
inline void styleMenu (juce::PopupMenu& m)
{
    juce::SharedResourcePointer<PolarMenuLook> look;   // (the window holds one for as long as it is there)
    if (PixelFont::polar && modern::live().polar()) m.setLookAndFeel (&look.get());
}
} // namespace prv::ui
