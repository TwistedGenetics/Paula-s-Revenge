// Paula's Revenge - an instrument's UTILITY: WIDTH, MONO BELOW and VOLUME (the instrument's VOL itself,
// so moving either one moves the other), on the PARAMS page and a plug-in instrument's page
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"

namespace prv::ui
{
class UtilityStrip : public juce::Component
{
public:
    explicit UtilityStrip (PaulaProcessor& p) : proc (p)
    {
        width.labelChars = 5; mono.labelChars = 4; vol.labelChars = 3;
        width.valueChars = 4.5f; mono.valueChars = 6.5f; vol.valueChars = 2.5f;
        width.format = [] (float v) { return juce::String (juce::roundToInt (v * 200.0f)) + "%"; };
        width.defaultValue = 0.5f;
        mono.format = [] (float v) { const int hz = sliderToHz (v); return hz == 0 ? juce::String ("OFF") : "<" + juce::String (hz) + "HZ"; };
        mono.defaultValue = 0.0f;
        vol.format = [] (float v) { return juce::String (juce::roundToInt (v * 64.0f)); };
        vol.defaultValue = 1.0f;
        width.onChange = [this] (float v) { setWidth (v * 2.0f); };
        mono.onChange  = [this] (float v) { setMonoBelow (sliderToHz (v)); };
        vol.onChange   = [this] (float v) { setVolume (juce::roundToInt (v * 64.0f)); };
        steepBtn.onClick = [this] { setSteep (steepBtn.getToggleState()); };
        for (auto* s : { &width, &mono, &vol }) addAndMakeVisible (s);
        addAndMakeVisible (steepBtn);
    }

    std::function<void()> onChanged;
    std::function<void (const juce::String&)> onStatus;

    // (tests use these too)
    void setWidth (float w)
    {
        w = juce::jlimit (0.0f, 2.0f, std::round (w * 100.0f) / 100.0f);
        edit ("UTILITY WIDTH", [w] (Instrument& in) { in.utilWidth = w; });
        if (onStatus) onStatus ("WIDTH " + juce::String (juce::roundToInt (w * 100.0f)) + "%" + (w == 0.0f ? " (MONO)" : w == 1.0f ? " (AS IT IS)" : ""));
    }
    void setMonoBelow (int hz)
    {
        hz = hz <= 0 ? 0 : juce::jlimit (20, 500, hz);
        edit ("UTILITY MONO BELOW", [hz] (Instrument& in) { in.utilMonoHz = hz; });
        if (onStatus) onStatus (hz == 0 ? juce::String ("MONO BELOW: OFF") : "MONO BELOW " + juce::String (hz) + " HZ: THE LOWS IN THE MIDDLE");
    }
    void setSteep (bool on)
    {
        edit ("UTILITY MONO SLOPE", [on] (Instrument& in) { in.utilSteep = on; });
        if (onStatus) onStatus (on ? "MONO BELOW: STEEP (48 DB/OCT) - THE LOWS GO FULLY MONO CLOSE TO THE SPLIT"
                                   : "MONO BELOW: GENTLE (24 DB/OCT)");
    }
    void setVolume (int v)
    {
        v = juce::jlimit (0, 64, v);
        // (the same history step as the instrument list's VOL, so the two are one control)
        proc.history.instrument (proc.editorState.instrument, "INSTRUMENT VOLUME", true);
        proc.withLock ([&] { inst().volume = v; });
        refresh();
        if (onChanged) onChanged();
    }

    void refresh()
    {
        const auto& in = inst();
        width.setValue (in.utilWidth * 0.5f);
        mono.setValue (hzToSlider (in.utilMonoHz));
        vol.setValue (in.volume / 64.0f);
        steepBtn.setToggleState (in.utilSteep, juce::dontSendNotification);
        const bool can = ! in.isMidiOut() && ! in.isCvOut();
        for (auto* s : std::initializer_list<juce::Component*> { &width, &mono, &steepBtn }) { s->setEnabled (can); s->setAlpha (can ? 1.0f : 0.4f); }
    }

    // (Mac feedback MF-006; POLAR's PARAMS page) WIDTH, MONO and VOL as rotaries side by side (the FX page's dial), STEEP under MONO;
    // off (the plug-in instrument page, other skins): the row of sliders as before
    bool knobs = false;
    float dialUnits = 12.0f;
    int cellW = 0, cellH = 0;   // (knobs: the page's knob cell - WIDTH MONO over VOL STEEP, two by two)
    // (MF-006 R2) the PARAMS page's VOLUME module places them itself (bounds inside this strip): VOL, WIDTH, MONO and STEEP
    bool placed = false;
    juce::Rectangle<int> volR, widthR, monoR, steepR;
    float volDialUnits = 0;
    void resized() override
    {
        for (auto* s : { &width, &mono, &vol }) { s->rotary = knobs; s->knob = knobs; if (knobs) s->dialPx = dialUnits; s->nameBelow = knobs && placed; }
        if (! knobs) steepBtn.getProperties().remove ("prvTextH");
        if (knobs && placed)
        {
            if (volDialUnits > 0) vol.dialPx = volDialUnits;   // (VOL: the module's large knob)
            vol.setBounds (volR); width.setBounds (widthR); mono.setBounds (monoR); steepBtn.setBounds (steepR);   // (its key text: the page's)
            return;
        }
        if (knobs)
        {
            auto r = getLocalBounds();
            const float px = Theme::px;
            const int kg = 2 * (int) std::max (2.0f, px);
            const int w = cellW > 0 ? cellW : (r.getWidth() - kg) / 2, h = cellH > 0 ? cellH : (r.getHeight() - kg) / 2;
            auto top = r.removeFromTop (h); r.removeFromTop (kg);
            width.setBounds (top.removeFromLeft (w)); top.removeFromLeft (kg);
            mono.setBounds (top.removeFromLeft (w));
            auto bottom = r.removeFromTop (h);
            vol.setBounds (bottom.removeFromLeft (w)); bottom.removeFromLeft (kg);
            steepBtn.setBounds (bottom.removeFromLeft (w).withSizeKeepingCentre (w, (int) (px * 11)));   // (MONO's slope: under MONO)
            steepBtn.getProperties().set ("prvTextH", 16);   // (POLAR's key text a size smaller: STEEP inside a knob cell's width)
            return;
        }
        auto r = getLocalBounds();
        const int gap = (int) std::max (2.0f, Theme::px * 1.5f);
        const int steepW = (int) (Theme::px * 6 * 5 + Theme::px * 4);
        const int room = r.getWidth() - gap * 10 - steepW;
        width.setBounds (r.removeFromLeft (room * 33 / 100)); r.removeFromLeft (gap * 4);
        mono.setBounds (r.removeFromLeft (room * 40 / 100)); r.removeFromLeft (gap);
        steepBtn.setBounds (r.removeFromLeft (steepW)); r.removeFromLeft (gap * 4);
        vol.setBounds (r);
    }

    // MONO BELOW's slider: OFF at the left, then 20 .. 500 Hz (logarithmic)
    static int sliderToHz (float v)
    {
        if (v < 0.04f) return 0;
        const float t = (v - 0.04f) / 0.96f;
        return juce::roundToInt (20.0f * std::pow (25.0f, juce::jlimit (0.0f, 1.0f, t)));
    }
    static float hzToSlider (int hz)
    {
        if (hz <= 0) return 0.0f;
        return 0.04f + 0.96f * (float) (std::log ((double) juce::jlimit (20, 500, hz) / 20.0) / std::log (25.0));
    }

    PixSlider width { "WIDTH" }, mono { "MONO" }, vol { "VOL" };
    PixButton steepBtn { "STEEP", true };   // MONO at 48 dB/oct

private:
    PaulaProcessor& proc;
    Instrument& inst() { return proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)]; }
    template <typename Fn> void edit (const juce::String& what, Fn&& fn)
    {
        proc.history.instrument (proc.editorState.instrument, what, true);
        proc.withLock ([&] { fn (inst()); });
        refresh();
        if (onChanged) onChanged();
    }
};
} // namespace prv::ui
