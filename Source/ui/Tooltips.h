#pragma once
// (Beta 2, workstream A) Tooltips for the modern and heritage skins: what a control is, its range and default, and what the mouse
// does to it. A control carries its words in the component property "prvTip" (no widget class changes). Shown only when the skin
// presents instruments as MODERN or HERITAGE (MUTATOR, POLAR and their HERITAGE skins): the 21 retro skins behave exactly as before.
// Drawn large and high-contrast: dark text on a near-white card, the host's label face, the accent as a thin edge.
#include <JuceHeader.h>
#include "Widgets.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
inline void setTip (juce::Component* c, const juce::String& tip) { if (c != nullptr) c->getProperties().set ("prvTip", tip); }

class TipLook : public juce::LookAndFeel_V4
{
public:
    static float textHeight() { return 16.0f * juce::jmax (1.0f, modern::live().scale); }
    juce::Rectangle<int> getTooltipBounds (const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> area) override
    {
        auto lay = layout (tip, 420.0f);
        const int w = (int) std::ceil (lay.getWidth()) + 24, h = (int) std::ceil (lay.getHeight()) + 16;
        return juce::Rectangle<int> (pos.x > area.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                                     pos.y > area.getCentreY() ? pos.y - (h + 8) : pos.y + 22, w, h).constrainedWithin (area);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& tip, int width, int height) override
    {
        const auto& t = modern::live();
        auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height);
        g.setColour (juce::Colour (0xfff7f7f4));                 // near white
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (t.accent.withAlpha (1.0f));
        g.drawRoundedRectangle (r.reduced (0.75f), 5.0f, 1.5f);
        layout (tip, (float) width - 24.0f).draw (g, r.reduced (12.0f, 8.0f));
    }
private:
    static juce::TextLayout layout (const juce::String& tip, float maxW)
    {
        const auto& t = modern::live();
        juce::AttributedString s;
        const auto lines = juce::StringArray::fromLines (tip);
        for (int i = 0; i < lines.size(); ++i)
            s.append (lines[i] + (i + 1 < lines.size() ? "\n" : ""),
                      i == 0 ? t.label (textHeight()) : t.labelLight (textHeight() - 1.0f),
                      i == 0 ? juce::Colour (0xff111111) : juce::Colour (0xff2a2a2a));   // (dark on light: contrast > 12:1)
        s.setWordWrap (juce::AttributedString::byWord);
        juce::TextLayout lay; lay.createLayout (s, maxW);
        return lay;
    }
};

class TipWindow : public juce::TooltipWindow
{
public:
    explicit TipWindow (juce::Component* parent) : juce::TooltipWindow (parent, 600) { setLookAndFeel (&look); setInterceptsMouseClicks (false, false); }   // (NEW-085: a tip never takes the press or the drop meant for the control under it)
    ~TipWindow() override { setLookAndFeel (nullptr); }
    static bool active() { return Theme::presentationOf (Theme::skin.id) != Theme::Presentation::Vintage; }
    juce::String getTipFor (juce::Component& c) override
    {
        if (! active() || juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) return {};
        for (auto* p = &c; p != nullptr; p = p->getParentComponent())   // (a control's own parts carry their control's words)
        {
            if (p->getProperties().contains ("prvTip")) return p->getProperties()["prvTip"].toString();
            if (dynamic_cast<juce::TooltipClient*> (p) != nullptr) break;
        }
        return juce::TooltipWindow::getTipFor (c);
    }
private:
    TipLook look;
};
} // namespace prv::ui
