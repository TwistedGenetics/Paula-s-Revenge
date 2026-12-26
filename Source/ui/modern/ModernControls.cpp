// Paula's Revenge - the modern component library (see ModernControls.h)
#include "../PolarMenu.h"
#include "ModernControls.h"

namespace prv::ui::modern
{
void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float labelH = name.isNotEmpty() ? tokens.s (tokens.polar() ? 26 : 22) : 0.0f;
    auto lab = r.removeFromBottom (labelH);
    auto val = showValue ? r.removeFromBottom (tokens.s (18)) : juce::Rectangle<float> {};
    paint::knob (g, r, tokens, value, bipolar, modFrom, modTo, modLive, steps, state());
    if (showValue)
        paint::text (g, valueText ? valueText (value) : juce::String (juce::roundToInt (value * 100)) + "%", val, tokens.mono (12),
                     isEnabled() ? tokens.text : tokens.disabledText, juce::Justification::centred);
    if (name.isNotEmpty())
        paint::text (g, tokens.caps (name), lab, tokens.polar() ? tokens.label (23) : tokens.label (16.5f),
                     isEnabled() ? tokens.fieldLabel : tokens.disabledText, juce::Justification::centred);
}
void Knob::mouseDown (const juce::MouseEvent&) { dragStart = value; repaint(); }
void Knob::mouseDrag (const juce::MouseEvent& e)
{
    const float sens = e.mods.isShiftDown() ? 0.0008f : 0.005f;   // (shift: fine adjustment)
    set (dragStart - (float) e.getDistanceFromDragStartY() * sens + (float) e.getDistanceFromDragStartX() * sens * 0.25f);
}
void Knob::set (float v)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    if (steps > 1) v = std::round (v * (float) (steps - 1)) / (float) (steps - 1);
    if (v == value) return;
    value = v;
    if (onChange) onChange (value);
    repaint();
}

void Key::mouseUp (const juce::MouseEvent& e)
{
    if (isEnabled() && getLocalBounds().contains (e.getPosition()))
    {
        if (toggle) on = ! on;
        if (onClick) onClick (on);
    }
    repaint();
}

void HSlider::mouseDrag (const juce::MouseEvent& e)
{
    auto r = getLocalBounds().toFloat().reduced (tokens.s (10), 0);
    value = juce::jlimit (0.0f, 1.0f, ((float) e.x - r.getX()) / r.getWidth());
    if (onChange) onChange (value);
    repaint();
}

void Fader::mouseDrag (const juce::MouseEvent& e)
{
    auto r = getLocalBounds().toFloat().reduced (0, tokens.s (13));
    value = juce::jlimit (0.0f, 1.0f, (r.getBottom() - (float) e.y) / r.getHeight());
    if (onChange) onChange (value);
    repaint();
}

void Led::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const float d = tokens.s (tokens.polar() ? 13 : 14);
    paint::led (g, { r.getX() + d * 0.8f, r.getCentreY() }, d, tokens, on, colour, 0.6f);
    if (text.isNotEmpty())
        paint::text (g, tokens.caps (text), r.withTrimmedLeft (d * 1.8f), tokens.polar() ? tokens.label (23) : tokens.label (17.5f),
                     on ? tokens.text : tokens.muted, juce::Justification::centredLeft);
}

void Dropdown::mouseUp (const juce::MouseEvent&)
{
    if (items.isEmpty()) return;
    juce::PopupMenu m;
    for (int i = 0; i < items.size(); ++i) m.addItem (i + 1, items[i], true, items[i] == text);
    juce::Component::SafePointer<Dropdown> safe (this);
    prv::ui::styleMenu (m); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r)
    {
        if (safe == nullptr || r <= 0) return;
        safe->text = safe->items[r - 1];
        if (safe->onChoose) safe->onChoose (r - 1);
        safe->repaint();
    });
}

void Spectrum::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    paint::well (g, r, tokens, true);
    paint::spectrum (g, r.reduced (tokens.s (12), tokens.s (8)), tokens, bars.data(), peaks.size() == bars.size() ? peaks.data() : nullptr, (int) bars.size());
}

void Waveform::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    paint::well (g, r, tokens, true);
    auto inner = r.reduced (tokens.s (6), tokens.s (4));
    if (caption.isNotEmpty())
    {
        auto cap = inner.removeFromRight (tokens.s (110));
        paint::text (g, caption, cap, tokens.mono (19), tokens.text, juce::Justification::centredRight);
    }
    paint::waveform (g, inner, tokens, samples.data(), (int) samples.size());
}

juce::Rectangle<int> Plate::content() const
{
    auto r = getLocalBounds().toFloat().reduced (tokens.s (2)).reduced (tokens.s (16), tokens.s (6));
    if (title.isNotEmpty()) r.removeFromTop (tokens.s (tokens.polar() ? 30 : 24) + tokens.s (8));
    return r.toNearestInt();
}

void Text::paint (juce::Graphics& g)
{
    const auto f = mono ? tokens.mono (height) : light ? tokens.labelLight (height) : tokens.label (height);
    const auto ink = ! colour.isTransparent() ? colour : (mutedInk ? tokens.fieldLabel : tokens.text);
    paint::text (g, mono ? text : tokens.caps (text), getLocalBounds().toFloat(), f, ink, just);
}

void applyLook (juce::Component& c, Look l, float scale)
{
    if (auto* m = dynamic_cast<ModernComponent*> (&c)) m->setLook (l, scale);
    for (auto* k : c.getChildren()) applyLook (*k, l, scale);
}
} // namespace prv::ui::modern
