// Paula's Revenge - (Mac feedback MF-001; POLAR) the MORPH FILTER's LFO SHAPE: a compact waveform selector with a preview.
// Its name over a well showing two cycles of the waveform chosen - drawn by the engine's own modWaveShape, the function the
// effect plays (S&H: the effect's own held values after a reset; three cycles) - and under that six keys, SINE, TRIANGLE, SAW UP (rising
// ramp), SAW DOWN (falling ramp), SQUARE and S&H, each with its waveform, the chosen one lit as POLAR's keys are. A click picks a
// shape, the wheel steps through them. It only reports a pick (onPick); the page writes the slot's control (one undo step).
// Other skins keep the control as a knob (the selector is POLAR's: INTERFACE_ALIGNMENT_REGISTER.md).
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "modern/ModernTheme.h"
#include "../engine/Modulation.h"

namespace prv::ui
{
class LfoShapeSelector : public juce::Component
{
public:
    std::function<void (int shape)> onPick;
    static constexpr int kPreviewCycles = 3;   // (the preview: three cycles; a key's icon one - S&H's four held steps)
    int  shape() const { return current; }
    void setShape (int s) { s = juce::jlimit (0, prv::kModWaveShapes - 1, s); if (s != current) { current = s; repaint(); } }
    void setDimmed (bool d) { if (d != dimmed) { dimmed = d; repaint(); } }   // (a bypassed effect)

    // the waveform at x (0..1 across `cycles` cycles), -1..1, as the effect plays it (S&H: its held values after a reset)
    static float previewAt (int shape, double x01, int cycles)
    {
        const double ph = x01 * cycles;
        const int cycle = std::min (cycles - 1, (int) ph);
        float held = 0.5f;
        if (shape == prv::kModWaveShapes - 1)
        {
            uint32_t seed = 0x2545f491u;   // (MorphFx: the same sequence from its reset)
            for (int k = 0; k <= cycle; ++k) { seed = seed * 1664525u + 1013904223u; held = (float) (seed >> 8) * (1.0f / 16777216.0f); }
        }
        return prv::modWaveShape (shape, ph - std::floor (ph), held);
    }
    static juce::Path wavePath (int shape, juce::Rectangle<float> r, int cycles, int points)
    {
        juce::Path p;
        for (int i = 0; i <= points; ++i)
        {
            const double x = (double) i / points;
            const float y = r.getCentreY() - previewAt (shape, std::min (x, 0.999999), cycles) * r.getHeight() * 0.5f;
            const float xx = r.getX() + (float) x * r.getWidth();
            if (i == 0) p.startNewSubPath (xx, y); else p.lineTo (xx, y);
        }
        return p;
    }
    juce::Rectangle<float> keyArea (int i) const
    {
        const auto k = keysRow();
        const float gap = Theme::px * 1.0f, w = (k.getWidth() - gap * (float) (prv::kModWaveShapes - 1)) / (float) prv::kModWaveShapes;
        return { k.getX() + (float) i * (w + gap), k.getY(), w, k.getHeight() };
    }

    void paint (juce::Graphics& g) override
    {
        namespace M = modern;
        const auto& T = M::live();
        const float px = Theme::px;
        auto a = getLocalBounds().toFloat();
        const float nameH = std::min (a.getHeight() * 0.24f, px * 8.0f);
        const auto ink = dimmed ? T.disabledText : T.text;
        M::paint::text (g, T.polar() ? "LFO SHAPE" + juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String (prv::modWaveShapeName (current)) : juce::String ("LFO SHAPE"), a.removeFromTop (nameH), T.polar() ? T.label (15.6f) : T.mono (nameH * 0.78f), ink, juce::Justification::centred);
        // the preview: two cycles in the well, a centre line, the shape's name in its corner
        const auto well = previewArea();
        M::paint::well (g, well, T);
        const auto in = well.reduced (px * 2.5f, px * 2.0f);
        g.setColour (T.muted.withAlpha (0.35f));
        g.fillRect (in.getX(), in.getCentreY(), in.getWidth(), std::max (1.0f, px * 0.3f));
        const auto wave = wavePath (current, in, kPreviewCycles, std::max (64, (int) in.getWidth()));
        const auto col = dimmed ? T.disabledText : T.accent;
        g.setColour (col.withAlpha (0.25f)); g.strokePath (wave, juce::PathStrokeType (std::max (3.0f, px * 1.6f), juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        g.setColour (col); g.strokePath (wave, juce::PathStrokeType (std::max (1.5f, px * 0.6f), juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        if (! T.polar()) M::paint::text (g, prv::modWaveShapeName (current), well.reduced (px * 2.0f, px * 0.8f).removeFromBottom (nameH * 0.8f), T.polar() ? T.label (13.2f) : T.mono (nameH * 0.62f),
                        dimmed ? T.disabledText : T.muted, juce::Justification::bottomRight);
        // the keys: each with its waveform, the chosen one lit
        for (int i = 0; i < prv::kModWaveShapes; ++i)
        {
            const auto k = keyArea (i);
            M::State st; st.enabled = ! dimmed; st.hover = hoverKey == i;
            M::paint::key (g, k, T, {}, i == current, M::KeyKind::Normal, st, nameH * 0.7f);
            const auto ic = k.reduced (k.getWidth() * 0.2f, k.getHeight() * 0.3f);
            g.setColour (i == current ? juce::Colours::white : ink.withAlpha (0.85f));
            g.strokePath (wavePath (i, ic, i == prv::kModWaveShapes - 1 ? 4 : 1, 24), juce::PathStrokeType (std::max (1.2f, px * 0.45f), juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < prv::kModWaveShapes; ++i)
            if (keyArea (i).contains (e.position)) { pick (i); return; }
        if (previewArea().contains (e.position)) pick ((current + 1) % prv::kModWaveShapes);   // (the picture: the next one)
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        int h = -1;
        for (int i = 0; i < prv::kModWaveShapes; ++i) if (keyArea (i).contains (e.position)) h = i;
        if (h != hoverKey) { hoverKey = h; repaint(); }
    }
    void mouseExit (const juce::MouseEvent&) override { if (hoverKey >= 0) { hoverKey = -1; repaint(); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        wheel += w.deltaY;
        if (std::abs (wheel) < 0.12f) return;
        const int step = wheel > 0 ? -1 : 1;
        wheel = 0;
        pick (juce::jlimit (0, prv::kModWaveShapes - 1, current + step));
    }

private:
    int current = 0, hoverKey = -1;
    bool dimmed = false;
    float wheel = 0;
    void pick (int s) { if (s == current) return; current = s; repaint(); if (onPick) onPick (s); }
    juce::Rectangle<float> keysRow() const
    {
        const float px = Theme::px;
        auto a = getLocalBounds().toFloat();
        const float nameH = std::min (a.getHeight() * 0.24f, px * 8.0f);
        return a.removeFromBottom (std::max (nameH * 1.25f, px * 9.0f)).reduced (px * 1.0f, 0);
    }
    juce::Rectangle<float> previewArea() const
    {
        const float px = Theme::px;
        auto a = getLocalBounds().toFloat();
        const float nameH = std::min (a.getHeight() * 0.24f, px * 8.0f);
        a.removeFromTop (nameH);
        a.removeFromBottom (std::max (nameH * 1.25f, px * 9.0f) + px * 2.0f);
        return a.reduced (px * 1.0f, px * 0.5f);
    }
};
} // namespace prv::ui
