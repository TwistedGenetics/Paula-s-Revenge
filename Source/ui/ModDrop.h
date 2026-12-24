// Paula's Revenge - (PW.6) mapping by drag and drop: a dock source dragged onto a control. Every control modulation can move says which one
// it is (setModTarget: asked where the mouse is, so a list or a graph can answer for its row or point); the dock asks what lies under the
// mouse (modTargetAt), marks it (ModDropMark) and maps it when let go. The same words as a right-click's MAP MODULATION: BankEdit does both.
#pragma once

#include <JuceHeader.h>
#include <functional>

namespace prv::ui
{
struct ModTargetRef { int target = -1, param = -1; juce::String name; juce::Rectangle<int> area; bool valid() const { return target >= 0 && param >= 0; } };   // (area: in the component, empty: all of it)

struct ModTargetProvider : juce::ReferenceCountedObject
{
    std::function<ModTargetRef (juce::Point<float>)> ask;
};
inline void setModTarget (juce::Component& c, std::function<ModTargetRef (juce::Point<float>)> ask)
{
    auto* p = new ModTargetProvider();
    p->ask = std::move (ask);
    c.getProperties().set ("prvModTarget", juce::var (p));
}
// the control at a point of `top` (a window's whole content): the nearest component up from the one under the mouse that names one
inline ModTargetRef modTargetAt (juce::Component& top, juce::Point<float> at, juce::Component** which = nullptr)
{
    for (auto* c = top.getComponentAt (at.toInt()); c != nullptr; c = c->getParentComponent())
    {
        if (auto* p = dynamic_cast<ModTargetProvider*> (c->getProperties()["prvModTarget"].getObject()))
            if (p->ask)
            {
                const auto r = p->ask (c->getLocalPoint (&top, at));
                if (r.valid()) { if (which != nullptr) *which = c; return r; }
            }
        if (c == &top) break;
    }
    return {};
}

// the dashed outline on the control a drag is over
class ModDropMark : public juce::Component
{
public:
    ModDropMark() { setInterceptsMouseClicks (false, false); setAlwaysOnTop (true); }
    juce::Colour colour { 0xff82e8f8 };
    void paint (juce::Graphics& g) override
    {
        juce::Path p, d;
        p.addRoundedRectangle (getLocalBounds().toFloat().reduced (2.0f), 5.0f);
        const float dash[] = { 7.0f, 4.0f };
        juce::PathStrokeType (2.5f).createDashedStroke (d, p, dash, 2);
        g.setColour (colour); g.fillPath (d);
    }
};
} // namespace prv::ui
