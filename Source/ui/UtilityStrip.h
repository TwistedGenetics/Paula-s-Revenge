// Paula's Revenge - an instrument's UTILITY: WIDTH, MONO BELOW and VOLUME (the instrument's VOL itself,
// so moving either one moves the other), on the PARAMS page and a plug-in instrument's page
#pragma once
#include "BankEdit.h"   // (MOD-V4 B)

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "Tooltips.h"

namespace prv::ui
{
class UtilityStrip : public juce::Component
{
public:
    explicit UtilityStrip (PaulaProcessor& p) : proc (p)
    {
        width.labelChars = 5; mono.labelChars = 4; vol.labelChars = 3; out.labelChars = 3;
        width.valueChars = 4.5f; mono.valueChars = 6.5f; vol.valueChars = 2.5f; out.valueChars = 6.5f;
        width.format = [] (float v) { return juce::String (juce::roundToInt (v * 200.0f)) + "%"; };
        width.defaultValue = 0.5f;
        mono.format = [] (float v) { const int hz = sliderToHz (v); return hz == 0 ? juce::String ("OFF") : "<" + juce::String (hz) + "HZ"; };
        mono.defaultValue = 0.0f;
        vol.format = [] (float v) { return juce::String (juce::roundToInt (v * 64.0f)); };
        vol.defaultValue = 1.0f;
        out.format = [] (float v) { return outText (sliderToDb (v)); };
        out.defaultValue = dbToSlider (0.0f);
        width.onChange = [this] (float v) { setWidth (v * 2.0f); };
        mono.onChange  = [this] (float v) { setMonoBelow (sliderToHz (v)); };
        vol.onChange   = [this] (float v) { setVolume (juce::roundToInt (v * 64.0f)); };
        out.onChange   = [this] (float v) { setOut (sliderToDb (v)); };
        steepBtn.onClick = [this] { setSteep (steepBtn.getToggleState()); };
        for (auto* s : { &width, &mono, &vol, &out }) addAndMakeVisible (s);
        addAndMakeVisible (steepBtn);
        // (MOD-V4 B, M-11) VOL and OUT are modulation destinations: right-click MAP MODULATION (the instrument's bank), the ring drags the dock's source
        for (int c : { 0, 1, (int) kShapeWidth })   // (R01: WIDTH too)
        {
            auto& s = c == 0 ? vol : c == 1 ? out : width;
            s.onRightClick = [this, c]
            {
                const int i = proc.editorState.instrument;
                if (i < 0 || i >= kMixInstruments) return;
                juce::Component::SafePointer<UtilityStrip> safe (this);
                auto items = bankMenuItems (proc, kModInstStripBase + i, c, bankName (proc.song, i) + ": " + instStripParamName (c),
                                            [safe] (const juce::String& m) { if (safe && safe->onStatus) safe->onStatus (m); });
                showMenu (instStripParamName (c), std::move (items));
            };
            setModTarget (s, [this, c] (juce::Point<float>) -> ModTargetRef   // (PW.6: a dock tab dropped on it)
            {
                const int i = proc.editorState.instrument;
                if (i < 0 || i >= kMixInstruments) return {};
                return { kModInstStripBase + i, c, bankName (proc.song, i) + ": " + instStripParamName (c), {} };
            });
            s.onRingDrag = [this, c] (float total, bool first) -> juce::String
            {
                const int i = proc.editorState.instrument;
                if (i < 0 || i >= kMixInstruments) return {};
                return ringDragBank (proc, kModInstStripBase + i, c, bankName (proc.song, i) + ": " + instStripParamName (c), total, first);
            };
        }
        setTip (&out, "OUT\nThe level leaving the instrument, after its EQ and effects. VOL sets how hard its sound goes into them (drive, "
                      "compression); OUT sets how loud it comes out. 0 DB: as it was. Double-click: 0 DB");
    }

    std::function<void()> onChanged;
    std::function<void (const juce::String&)> onStatus;

    // (PW.6) VOL's and OUT's rings: what moves them multiplies the level, so the reach is drawn from the value set
    void tickMods()
    {
        const int i = proc.editorState.instrument;
        for (int c = 0; c < 2; ++c)
        {
            auto& s = c == 0 ? vol : out;
            const auto br = i >= 0 && i < kMixInstruments ? bankReach (proc, kModInstStripBase + i, c) : BankReach {};
            auto at = [&] (float v)
            {
                const float m = std::max (0.0f, 1.0f + v);
                return juce::jlimit (0.0f, 1.0f, c == 0 ? s.value * m : dbToSlider (sliderToDb (s.value) + juce::Decibels::gainToDecibels (m, -100.0f)));
            };
            if (br.any) s.setMod (at (br.lo), at (br.hi), proc.player.isPlaying() || BankPreview::get().live (proc, i) ? at (br.now) : -2.0f);
            else s.setMod (-1, -1, -1);
            if (i >= 0 && i < kMixInstruments) dressModKnob (proc, s, kModInstStripBase + i, c);
        }
        if (i >= 0 && i < kMixInstruments) ringRoundValue (proc, width, kModInstStripBase + i, kShapeWidth);   // (R01)
    }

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

    // (Production Workflow item 29) OUT: the instrument's level after its EQ and effects, in 0.1 dB steps; one undo step a change
    void setOut (float db)
    {
        db = db <= Instrument::kOutMinDb + 0.05f ? Instrument::kOutMinDb : juce::jlimit (Instrument::kOutMinDb, Instrument::kOutMaxDb, std::round (db * 10.0f) / 10.0f);
        if (std::abs (db) < 0.05f) db = 0.0f;
        edit ("INSTRUMENT OUT", [db] (Instrument& in) { in.outDb = db; });
        if (onStatus) onStatus ("OUT " + outText (db) + ": THE LEVEL LEAVING THE INSTRUMENT, AFTER ITS EQ AND EFFECTS" + (db == 0.0f ? juce::String (" (AS IT WAS)") : juce::String()));
    }
    // (PW.4 native GUI check, NEW-066) under 0.05 dB either side reads 0.0: on Apple's compilers the slider's 0 dB comes back as -0.000002 dB
    // (a fused multiply-add) and read "-0.0 DB"
    static juce::String outText (float db) { if (std::abs (db) < 0.05f) db = 0.0f; return db <= Instrument::kOutMinDb ? juce::String ("-INF") : (db > 0.0f ? "+" : "") + juce::String (db, 1) + " DB"; }
    // OUT's slider: -INF at the left, -60 .. +12 dB in a line (0 dB at five sixths)
    static float sliderToDb (float v) { return Instrument::kOutMinDb + juce::jlimit (0.0f, 1.0f, v) * (Instrument::kOutMaxDb - Instrument::kOutMinDb); }
    static float dbToSlider (float db) { return (juce::jlimit (Instrument::kOutMinDb, Instrument::kOutMaxDb, db) - Instrument::kOutMinDb) / (Instrument::kOutMaxDb - Instrument::kOutMinDb); }

    void refresh()
    {
        const auto& in = inst();
        width.setValue (in.utilWidth * 0.5f);
        mono.setValue (hzToSlider (in.utilMonoHz));
        vol.setValue (in.volume / 64.0f);
        out.setValue (dbToSlider (in.outDb));
        steepBtn.setToggleState (in.utilSteep, juce::dontSendNotification);
        const bool can = ! in.isMidiOut() && ! in.isCvOut();
        for (auto* s : std::initializer_list<juce::Component*> { &width, &mono, &steepBtn, &out }) { s->setEnabled (can); s->setAlpha (can ? 1.0f : 0.4f); }
    }

    // (Mac feedback MF-006; POLAR's PARAMS page) WIDTH, MONO and VOL as rotaries side by side (the FX page's dial), STEEP under MONO;
    // off (the plug-in instrument page, other skins): the row of sliders as before
    bool knobs = false;
    float dialUnits = 12.0f;
    int cellW = 0, cellH = 0;   // (knobs: the page's knob cell - WIDTH MONO over VOL STEEP, two by two)
    // (MF-006 R2) the PARAMS page's VOLUME module places them itself (bounds inside this strip): VOL, WIDTH, MONO and STEEP
    bool placed = false;
    juce::Rectangle<int> volR, widthR, monoR, steepR, outR;   // (outR: item 29's OUT)
    float volDialUnits = 0;
    void resized() override
    {
        for (auto* s : { &width, &mono, &vol, &out }) { s->rotary = knobs; s->knob = knobs; if (knobs) s->dialPx = dialUnits; s->nameBelow = knobs && placed; }
        if (! knobs) steepBtn.getProperties().remove ("prvTextH");
        if (knobs && placed)
        {
            if (volDialUnits > 0) vol.dialPx = volDialUnits;   // (VOL: the module's large knob)
            vol.setBounds (volR); width.setBounds (widthR); mono.setBounds (monoR); steepBtn.setBounds (steepR);   // (its key text: the page's)
            out.setBounds (outR);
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
            out.setBounds (bottom.removeFromLeft (w));   // (item 29: OUT beside VOL)
            steepBtn.setBounds (mono.getBounds().removeFromBottom ((int) (px * 11)));   // (MONO's slope: at MONO's foot)
            steepBtn.getProperties().set ("prvTextH", 16);   // (POLAR's key text a size smaller: STEEP inside a knob cell's width)
            return;
        }
        auto r = getLocalBounds();
        const int gap = (int) std::max (2.0f, Theme::px * 1.5f);
        const int steepW = (int) (Theme::px * 6 * 5 + Theme::px * 4);
        const int room = r.getWidth() - gap * 10 - steepW;
        width.setBounds (r.removeFromLeft (room * 24 / 100)); r.removeFromLeft (gap * 4);
        mono.setBounds (r.removeFromLeft (room * 30 / 100)); r.removeFromLeft (gap);
        steepBtn.setBounds (r.removeFromLeft (steepW)); r.removeFromLeft (gap * 4);
        vol.setBounds (r.removeFromLeft ((r.getWidth() - gap * 4) * 2 / 5)); r.removeFromLeft (gap * 4);
        out.setBounds (r);   // (item 29: OUT after VOL)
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

    PixSlider width { "WIDTH" }, mono { "MONO" }, vol { "VOL" }, out { "OUT" };   // (out: item 29)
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
