// Paula's Revenge - (PW.6, the approved unified modulation design) one of the dock's settings: its name over a box holding its value. Three
// kinds: a value (drag up / down, SHIFT finer, the wheel, double-click for its default), a choice (a click opens its list) and a key (a
// click, or held down: MANUAL's TRIGGER)
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
// (PW.6) a key's words as large as its box takes, whole - never cut: its modern text height set from its size (a page's resized)
inline void fitKeyText (PixButton& b, float shareOfHeight = 0.66f)
{
    if (b.getWidth() <= 0 || b.getHeight() <= 0) return;   // (not laid out yet: no font of no height)
    const auto& T = modern::live();
    const auto words = b.getButtonText().toUpperCase();
    float h = (float) b.getHeight() * shareOfHeight;
    const float w = juce::GlyphArrangement::getStringWidth (T.label (h / T.scale), words), room = (float) b.getWidth() - 4.0f - 4.0f * T.scale;
    if (w > room && w > 0.0f) h *= room / w;
    b.getProperties().set ("prvTextH", std::max (1.0f, h / T.scale));
}

class DockField : public juce::Component
{
public:
    enum class Kind { Value, Choice, Key };
    DockField (const juce::String& n, Kind k) : kind (k) { setName (n); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
    Kind kind;
    float value = 0.0f, defaultValue = 0.0f;
    bool lit = false, linked = false;                         // (a key that is on; a value another modulator moves)
    bool bare = false;                                        // (the matrix: no name over it)
    juce::Colour textColour { 0x00000000 };
    juce::String text;                                        // a choice's or a key's words
    std::function<juce::String (float)> format = [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; };
    std::function<void (float, bool merge)> onChange;         // (merge: a drag's later moves)
    std::function<void()> onClick, onRightClick;
    std::function<void (bool down)> onHold;

    void setValue (float v, bool notify = false)              // (as PixSlider's: the tests turn it so)
    {
        v = juce::jlimit (0.0f, 1.0f, v);
        if (std::abs (v - value) < 1e-6f) return;
        value = v; repaint();
        if (notify && onChange) onChange (value, false);
    }
    void setText (const juce::String& t, bool isLit = false) { if (t != text || isLit != lit) { text = t; lit = isLit; repaint(); } }
    juce::String shown() const { return kind == Kind::Value ? format (value) : text; }
    void triggerClick() { if (onClick) onClick(); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! isEnabled()) { right = true; return; }
        moved = false; from = value; right = e.mods.isPopupMenu();
        if (right) { if (onRightClick) onRightClick(); return; }
        if (kind == Kind::Key && onHold) { held = true; onHold (true); repaint(); }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (right || kind != Kind::Value) return;
        const float d = (float) (-e.getDistanceFromDragStartY() + e.getDistanceFromDragStartX()) / (e.mods.isShiftDown() ? 1100.0f : 200.0f);
        if (! moved && std::abs (e.getDistanceFromDragStart()) < 3) return;
        const float v = juce::jlimit (0.0f, 1.0f, from + d);
        if (std::abs (v - value) < 1e-6f) return;
        value = v; repaint();
        if (onChange) onChange (value, moved);
        moved = true;
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (held) { held = false; if (onHold) onHold (false); repaint(); return; }
        if (! right && kind != Kind::Value && getLocalBounds().contains (e.getPosition()) && onClick) onClick();
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (kind == Kind::Value && ! e.mods.isPopupMenu()) setValue (defaultValue, true); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (kind != Kind::Value) return;
        const float v = juce::jlimit (0.0f, 1.0f, value + w.deltaY * 0.08f);
        if (std::abs (v - value) > 1e-6f) { value = v; repaint(); if (onChange) onChange (value, true); }
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    void paint (juce::Graphics& g) override
    {
        namespace M = modern;
        const auto& T = M::live();
        auto r = getLocalBounds().toFloat();
        if (! T.polar())   // (the other skins: as before PW.7)
        {
            const float nameH = bare ? 0.0f : r.getHeight() * 0.42f;
            auto fit = [&] (const juce::String& s, float h, float room) { auto f = T.label (h / T.scale); const float w = juce::GlyphArrangement::getStringWidth (f, s); return w > room && w > 0 ? T.label (std::max (0.6f * h, h * room / w) / T.scale) : f; };
            const auto name = r.removeFromTop (nameH);
            const auto nm = kind == Kind::Key ? juce::String() : getName();
            if (! bare) M::paint::text (g, nm, name.reduced (2.0f, 0), fit (nm, nameH * 0.86f, name.getWidth() - 4.0f), linked ? T.mod : juce::Colour (0xffafbed1), juce::Justification::centredLeft);
            const bool on = lit || held, hover = isMouseOver();
            auto box = r.reduced (1.0f);
            g.setColour (kind == Kind::Key ? (on ? juce::Colour (0xff185267) : juce::Colour (0xff2a3541)) : juce::Colour (0xff141b24));
            g.fillRoundedRectangle (box, 3.0f);
            g.setColour (on ? T.accent : hover ? juce::Colour (0xff52d8ff) : juce::Colour (0xff475764));
            g.drawRoundedRectangle (box, 3.0f, on ? 1.6f : 1.0f);
            auto words = box.reduced (5.0f, 0);
            if (kind == Kind::Choice)
            {
                const auto a = words.removeFromRight (box.getHeight() * 0.42f).withSizeKeepingCentre (box.getHeight() * 0.32f, box.getHeight() * 0.2f);
                juce::Path v; v.startNewSubPath (a.getX(), a.getY()); v.lineTo (a.getCentreX(), a.getBottom()); v.lineTo (a.getRight(), a.getY());
                g.setColour (T.text); g.strokePath (v, juce::PathStrokeType (1.6f));
            }
            const auto s = shown();
            M::paint::text (g, s, words, fit (s, box.getHeight() * 0.66f, words.getWidth()), ! isEnabled() ? T.disabledText : textColour.isTransparent() ? T.text : textColour, kind == Kind::Key ? juce::Justification::centred : juce::Justification::centredLeft);
            return;
        }
        // (PW.7) the approved dock's fields: a small name over a box - a list to pick from, a number, or a key
        namespace P = M::polar;
        const float nameH = bare ? 0.0f : r.getHeight() * 0.40f;
        const auto name = r.removeFromTop (nameH);
        const auto nm = kind == Kind::Key ? juce::String() : getName();
        if (! bare) M::paint::textFit (g, nm, name.withTrimmedLeft (1.0f), T, false, linked ? T.mod : P::col::of (0xa9b8c5), juce::Justification::centredLeft, std::min (T.s (P::css (12)), nameH / 0.8f));
        M::State st; st.enabled = isEnabled(); st.hover = isMouseOver(); st.pressed = held;
        const auto box = r.reduced (0.5f);
        const auto s = shown();
        if (kind == Kind::Key) { P::key (g, box, T, s, lit || held, M::KeyKind::Normal, st, 0); return; }
        if (kind == Kind::Choice && textColour.isTransparent() && ! lit) { P::choice (g, box, T, s, st); return; }
        P::field (g, box, T, lit);
        if (st.hover && st.enabled && ! lit) { g.setColour (P::col::of (0x77b8cf)); g.drawRoundedRectangle (box.reduced (0.5f), T.s (3), 1.0f); }
        auto words = box.reduced (T.s (7), 0);
        if (kind == Kind::Choice)
        {
            const auto m = words.removeFromRight (T.s (12)).getCentre(); const float q = T.s (3.4f);
            juce::Path v; v.startNewSubPath (m.x - q, m.y - q * 0.5f); v.lineTo (m.x, m.y + q * 0.55f); v.lineTo (m.x + q, m.y - q * 0.5f);
            g.setColour (T.text); g.strokePath (v, juce::PathStrokeType (std::max (1.2f, T.s (1.7f))));
        }
        M::paint::textFit (g, s, words, T, false, ! isEnabled() ? T.disabledText : textColour.isTransparent() ? (lit ? P::col::of (0xbaf3ff) : T.text) : textColour, kind == Kind::Value ? juce::Justification::centred : juce::Justification::centredLeft, T.s (P::keyTextFor (box, T)));
    }

private:
    bool moved = false, right = false, held = false;
    float from = 0.0f;
};
} // namespace prv::ui
