// Paula's Revenge - the modern component library (GUI stage UI-1)
//
// Real JUCE components for the MUTATOR and POLAR skins, each drawn only by the painters in ModernTheme.h from its
// skin's tokens. They carry their own interaction state (hover, focus, pressed, disabled); forceState() pins one for
// the component gallery and screenshots. Values come from and go to callbacks, so they wrap existing controllers
// without moving any behaviour.
#pragma once

#include "ModernTheme.h"
#include <functional>

namespace prv::ui::modern
{
class ModernComponent : public juce::Component
{
public:
    void setLook (Look l, float scale = 1.0f) { tokens = Tokens::make (l, scale); repaint(); }
    const Tokens& tok() const { return tokens; }
    // pins a state for the gallery: -1 leaves it live
    void forceState (int hover, int focus, int pressed) { fHover = hover; fFocus = focus; fPressed = pressed; repaint(); }
    State state() const
    {
        State s;
        s.enabled = isEnabled();
        s.hover = fHover >= 0 ? fHover == 1 : isMouseOverOrDragging();
        s.focus = fFocus >= 0 ? fFocus == 1 : hasKeyboardFocus (false);
        s.pressed = fPressed >= 0 ? fPressed == 1 : (isMouseButtonDown() && isMouseOver());
        return s;
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
protected:
    ModernComponent() { setWantsKeyboardFocus (true); }
    Tokens tokens = Tokens::make (Look::Mutator, 1.0f);
    int fHover = -1, fFocus = -1, fPressed = -1;
};

// a rotary knob, its name under it and (optionally) its value
class Knob : public ModernComponent
{
public:
    juce::String name;
    float value = 0.5f, defaultValue = 0.5f;
    bool bipolar = false;
    int steps = 0;                       // > 1: a stepped knob
    float modFrom = -1, modTo = -1, modLive = -1;
    bool showValue = false;
    std::function<juce::String (float)> valueText;
    std::function<void (float)> onChange;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { set (defaultValue); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { set (value + w.deltaY * 0.05f); }
    void set (float v);
private:
    float dragStart = 0;
};

// a key: momentary or toggle; its kind decides its colour when on
class Key : public ModernComponent
{
public:
    juce::String text;
    bool on = false, toggle = true;
    KeyKind kind = KeyKind::Normal;
    float textHeight = 0;
    bool angled = false;                 // POLAR's view tabs
    std::function<void (bool)> onClick;
    void paint (juce::Graphics& g) override { paint::key (g, getLocalBounds().toFloat().reduced (tokens.s (1)), tokens, text, on, kind, state(), textHeight, angled && tokens.polar()); }
    void mouseDown (const juce::MouseEvent&) override { repaint(); }
    void mouseUp (const juce::MouseEvent& e) override;
};

class Tab : public Key
{
public:
    Tab() { angled = true; }
    void paint (juce::Graphics& g) override { paint::tab (g, getLocalBounds().toFloat().reduced (tokens.s (1)), tokens, text, on, state()); }
};

class HSlider : public ModernComponent
{
public:
    float value = 0.5f;
    float modFrom = -1, modTo = -1;
    std::function<void (float)> onChange;
    void paint (juce::Graphics& g) override { paint::hslider (g, getLocalBounds().toFloat().reduced (tokens.s (10), 0), tokens, value, state(), modFrom, modTo); }
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override;
};

class Fader : public ModernComponent
{
public:
    float value = 0.75f, unity = 0.75f;
    bool showScale = true;
    std::function<void (float)> onChange;
    void paint (juce::Graphics& g) override { paint::fader (g, getLocalBounds().toFloat(), tokens, value, unity, state(), showScale); }
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { value = unity; if (onChange) onChange (value); repaint(); }
};

class Meter : public ModernComponent
{
public:
    float level = 0, peak = 0;
    juce::Colour colour;                 // transparent: the skin's accent
    int segments = 0;
    Meter() { setWantsKeyboardFocus (false); setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override { paint::meter (g, getLocalBounds().toFloat().reduced (tokens.s (1.5f)), tokens, level, peak, colour.isTransparent() ? tokens.accent : colour, segments); }
};

class Led : public ModernComponent
{
public:
    bool on = false;
    juce::String text;
    juce::Colour colour;
    Led() { setWantsKeyboardFocus (false); }
    void paint (juce::Graphics&) override;
};

class NumberBox : public ModernComponent
{
public:
    juce::String label, value;
    float labelWidth = 0;
    void paint (juce::Graphics& g) override { paint::numberBox (g, getLocalBounds().toFloat(), tokens, label, value, state(), labelWidth); }
};

class Dropdown : public ModernComponent
{
public:
    juce::String text;
    juce::StringArray items;
    std::function<void (int)> onChoose;
    void paint (juce::Graphics& g) override { paint::dropdown (g, getLocalBounds().toFloat(), tokens, text, state()); }
    void mouseUp (const juce::MouseEvent&) override;
};

// a recessed screen with real data drawn into it (spectrum bars or a waveform)
class Spectrum : public ModernComponent
{
public:
    std::vector<float> bars, peaks;
    Spectrum() { setWantsKeyboardFocus (false); }
    void paint (juce::Graphics&) override;
};
class Waveform : public ModernComponent
{
public:
    std::vector<float> samples;
    juce::String caption;                // e.g. "44100 HZ", right-aligned in the screen
    Waveform() { setWantsKeyboardFocus (false); }
    void paint (juce::Graphics&) override;
};

// a plate (panel) with its section title; children are laid out by the owner inside content()
class Plate : public ModernComponent
{
public:
    juce::String title;
    Plate() { setWantsKeyboardFocus (false); setInterceptsMouseClicks (false, true); }
    juce::Rectangle<int> content() const;
    void paint (juce::Graphics& g) override { paint::plate (g, getLocalBounds().toFloat().reduced (tokens.s (2)), tokens, title); }
};

// a small label (field names, read-outs)
class Text : public ModernComponent
{
public:
    juce::String text;
    bool mono = false, mutedInk = true, light = false;
    float height = 15.5f;
    juce::Justification just = juce::Justification::centredLeft;
    juce::Colour colour;
    Text() { setWantsKeyboardFocus (false); setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override;
};

// apply a look (and scale) to a component and everything inside it
void applyLook (juce::Component&, Look, float scale);
} // namespace prv::ui::modern
