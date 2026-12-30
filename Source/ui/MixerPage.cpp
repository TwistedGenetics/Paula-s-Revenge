// Paula's Revenge - the mixer: channel strips, channel EQ page, effect editor page
#include "MixerPage.h"
#include "modern/PolarGrid.h"
#include "MeterScale.h"
#include "EqPresets.h"
#include "LfoShapeSelector.h"   // (Mac feedback MF-001)
#include "Tooltips.h"
#include "FxPresets.h"
#include "PresetBrowser.h"
#include "../engine/FxLibrary.h"
#include "ModPage.h"
#include "DeviceModPanel.h"
#include "GateStepEditor.h"
#include "ChoiceBox.h"
#include "InlineEdit.h"   // (Production Workflow item 11)
#include "FxSlotMenu.h"   // (Production Workflow items 5 + 36)
#include "MeterColours.h"
#include "SlotChooser.h"
#include "BankEdit.h"   // (MOD-V4 B: MAP MODULATION on the strips' controls)
#include "modern/ModernTheme.h"
#include "../engine/Effects.h"
#include "../engine/LowEnd.h"
#include "../engine/MixRouting.h"
#include "../engine/DuckRules.h"

namespace prv::ui
{
// ---------------------------------------------------------------------------
namespace mixmap
{
    float freqToSlider (float hz) { return juce::jlimit (0.0f, 1.0f, std::log10 (std::max (20.0f, hz) / 20.0f) / 3.0f); }
    float sliderToFreq (float v)  { return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, v)); }
    float gainToSlider (float db) { return juce::jlimit (0.0f, 1.0f, (db + 18.0f) / 36.0f); }
    float sliderToGain (float v)  { return std::round ((juce::jlimit (0.0f, 1.0f, v) * 36.0f - 18.0f) * 2.0f) / 2.0f; }   // 0.5 dB steps
    float qToSlider (float q)     { return juce::jlimit (0.0f, 1.0f, std::log (std::max (0.3f, q) / 0.3f) / std::log (8.0f / 0.3f)); }
    float sliderToQ (float v)     { return 0.3f * std::pow (8.0f / 0.3f, juce::jlimit (0.0f, 1.0f, v)); }
    juce::String panText (int pan)
    {
        if (pan < 0) return "AUTO";
        if (std::abs (pan - 128) <= 2) return "C";
        return juce::String (pan < 128 ? "L" : "R") + juce::String (juce::roundToInt (std::abs (pan - 128) / 127.0 * 100.0));
    }
}

namespace
{
    juce::String hzText (float hz) { return hz < 1000.0f ? juce::String (juce::roundToInt (hz)) + " HZ" : juce::String (hz / 1000.0f, hz < 10000.0f ? 2 : 1) + " KHZ"; }
    juce::String dbSigned (float db) { return (db > 0.0f ? "+" : "") + juce::String (db, 1) + " DB"; }
}

// ---------------------------------------------------------------------------
void MiniBar::setValue (float v, bool notify)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    if (v == value && ! notify) return;
    value = v;
    repaint();
    if (notify && onChange) onChange (v);
}

juce::String MiniBar::shownText (float roomPx, const std::function<float (const juce::String&)>& width) const
{
    // the longest that fits: label value suffix ("A 0% POST"), then the short label and value ("AP 0%"), then the value alone - never squashed
    const juce::String v = format (value);
    juce::StringArray tries;
    if (suffix.isNotEmpty()) tries.add ((label.isEmpty() ? v : label + " " + v) + " " + suffix);
    tries.add (label.isEmpty() ? v : label + " " + v);
    if (shortLabel.isNotEmpty()) tries.add (shortLabel + " " + v);
    for (const auto& t : tries) if (width (t) <= roomPx) return t;
    return v;
}

void MiniBar::paint (juce::Graphics& g)
{
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    if (modern::appliesTo (*this))
    {
        // (Beta 2) a modern bar: a recessed well, the amount lit in the accent (from the centre when bipolar), the words on it
        namespace M = modern;
        const auto& T = M::live();
        const bool pol = T.polar();
        if (pol) M::polar::field (g, r, T, false); else M::paint::well (g, r, T);
        if (showFill && pol)
        {
            // (PW.7: the amount as a line along the foot of its box, the words clear)
            auto in = r.reduced (T.s (3), T.s (2)); in = in.withTop (in.getBottom() - std::max (2.0f, T.s (2.5f)));
            const float c = in.getCentreX(), x = in.getX() + in.getWidth() * value;
            g.setColour (M::polar::col::of (0x3dc6f2).withAlpha (isEnabled() ? 0.95f : 0.35f)); g.fillRect (bipolar ? juce::Rectangle<float> (std::min (c, x), in.getY(), std::max (1.0f, std::abs (x - c)), in.getHeight()) : in.withWidth (in.getWidth() * value));
        }
        else if (showFill)
        {
            auto in = r.reduced (px * 0.8f);
            const float c = in.getCentreX(), x = in.getX() + in.getWidth() * value;
            const auto lit = bipolar ? juce::Rectangle<float> (std::min (c, x), in.getY(), std::max (px * 0.6f, std::abs (x - c)), in.getHeight())
                                     : in.withWidth (in.getWidth() * value);
            g.setGradientFill (juce::ColourGradient (T.sliderFrom.withAlpha (0.55f), lit.getX(), 0, T.sliderTo.withAlpha (0.75f), lit.getRight(), 0, false));
            g.fillRoundedRectangle (lit, px * 0.6f);
        }
        if (modLo >= 0.0f || modHandle)
        {
            const auto mc = modColour.isTransparent() ? T.mod : modColour;
            // (PW.6) the reach over the whole bar's height, faint, and full along its foot: the words stay their size, and readable
            if (modLo >= 0.0f)
            {
                auto in = r.reduced (px * 0.8f);
                const float a0 = juce::jlimit (0.0f, 1.0f, std::min (modLo, modHi)), a1 = juce::jlimit (0.0f, 1.0f, std::max (modLo, modHi));
                g.setColour (mc.withAlpha (0.26f)); g.fillRect (in.withX (in.getX() + in.getWidth() * a0).withWidth (in.getWidth() * (a1 - a0)));
                if (modNow >= 0.0f) { g.setColour (pc (0xffffffff).withAlpha (0.55f)); g.fillRect (in.withX (in.getX() + in.getWidth() * juce::jlimit (0.0f, 1.0f, modNow) - 0.75f).withWidth (1.5f)); }
            }
            // (MOD-V4 D) the reach along the foot, the marker where it is now; the foot lit as a handle while the dock can drag it (under the words)
            const auto foot = modFootArea();
            auto xAt = [&foot] (float v) { return foot.getX() + foot.getWidth() * juce::jlimit (0.0f, 1.0f, v); };
            if (modHandle) { g.setColour (mc.withAlpha (0.22f)); g.fillRoundedRectangle (foot, px * 0.5f); }
            if (modLo >= 0.0f)
            {
                const float x0 = xAt (std::min (modLo, modHi)), x1 = xAt (std::max (modLo, modHi));
                g.setColour (mc.withAlpha (0.85f));
                g.fillRoundedRectangle (juce::Rectangle<float> (x0, foot.getY(), std::max (px, x1 - x0), foot.getHeight()), px * 0.5f);
                if (modNow >= 0.0f)
                {
                    g.setColour (pc (0xffffffff));
                    g.fillRect (juce::Rectangle<float> (px * 1.4f, foot.getHeight()).withCentre ({ xAt (modNow), foot.getCentreY() }));   // (within the foot: the words stay clear)
                }
            }
        }
        const auto f = pol ? T.label (std::min (M::polar::css (12), r.getHeight() / T.scale * 0.66f)) : textH > 0 ? T.label (textH) : T.mono (std::min (r.getHeight() * 0.62f, px * 7.0f));
        const auto t = shownText (r.getWidth() - px * 2, [&f] (const juce::String& x) { return juce::GlyphArrangement::getStringWidth (f, x); });
        // (PW.6, as approved) what moves it, at the right of its own words where both fit; AUTO in its amber
        const auto tag = (automated ? juce::String ("AUTO ") : juce::String()) + modTag;
        if (tag.isNotEmpty())
        {
            const float wt = juce::GlyphArrangement::getStringWidth (f, tag), ww = juce::GlyphArrangement::getStringWidth (f, t);
            if (wt + ww + px * 5.0f <= r.getWidth())
            {
                M::paint::text (g, t, r.reduced (px * 1.5f, 0), f, isEnabled() ? T.text : T.disabledText, juce::Justification::centredLeft);
                M::paint::text (g, tag, r.reduced (px * 1.5f, 0), f, automated && modTag.isEmpty() ? pc (0xffffc45c) : modColour.isTransparent() ? T.mod : modColour, juce::Justification::centredRight);
                return;
            }
            if (automated) { g.setColour (pc (0xffffc45c)); g.fillEllipse (r.getRight() - px * 3.0f, r.getY() + px, px * 1.8f, px * 1.8f); }   // (no room for the word: its amber dot)
        }
        M::paint::text (g, t, r, f, isEnabled() ? T.text : T.disabledText, juce::Justification::centred);
        return;
    }
    g.setColour (Theme::palFor (*this).paper);
    g.fillRect (r);
    if (showFill)
    {
        g.setColour (&Theme::palFor (*this) == &Theme::darkPalette() ? Theme::palFor (*this).pressed : Theme::band);
        auto in = r.reduced (px * 0.5f);
        if (bipolar)
        {
            const float c = in.getCentreX(), x = in.getX() + in.getWidth() * value;
            g.fillRect (juce::Rectangle<float> (std::min (c, x), in.getY(), std::max (px, std::abs (x - c)), in.getHeight()));
        }
        else g.fillRect (in.withWidth (in.getWidth() * value));
    }
    Theme::bevel (g, r, false, std::max (1.0f, px * 0.5f), Theme::palFor (*this));
    const auto t = shownText (r.getWidth() - px * 2, [px] (const juce::String& x) { return PixelFont::textWidth (x, px) - px; });   // (never squashed)
    PixelFont::drawCentred (g, t, r, px, isEnabled() ? Theme::palFor (*this).ink : Theme::palFor (*this).faint);
}

juce::Rectangle<float> MiniBar::modFootArea() const
{
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat().reduced (1.0f + px * 0.8f);
    return r.removeFromBottom (std::max (2.0f, std::min (px * 1.0f, r.getHeight() * 0.16f)));
}

void MiniBar::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && onRightClick) { onRightClick(); return; }
    modDragging = modHandle && onModDrag != nullptr && modFootArea().expanded (0.0f, Theme::px * 1.6f).contains (e.position);   // (MOD-V4 D: the foot - a depth, not the value)
    if (modDragging) { modFirst = true; DragReadout::show (*this, label + " MODULATION DEPTH"); return; }
    if (onDragStart) onDragStart();
    dragStartValue = value;
    DragReadout::show (*this, label + " " + format (value));
}

void MiniBar::mouseDrag (const juce::MouseEvent& e)
{
    if (modDragging)
    {
        const float total = (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / std::max (40.0f, (float) getWidth() * 2.0f) * (e.mods.isShiftDown() ? 0.125f : 1.0f);
        const juce::String said = onModDrag ? onModDrag (total, modFirst) : juce::String();
        modFirst = false;
        if (said.isNotEmpty()) DragReadout::show (*this, said);
        return;
    }
    // relative and calm: the whole range takes about two widths of travel (Shift = fine)
    const float span = std::max (40.0f, (float) getWidth() * 2.0f) * (e.mods.isShiftDown() ? 8.0f : 1.0f);
    setValue (dragStartValue + (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / span, true);
    DragReadout::show (*this, label + " " + format (value));
}

void MiniBar::mouseUp (const juce::MouseEvent&) { modDragging = false; DragReadout::hide(); }

void MiniBar::mouseDoubleClick (const juce::MouseEvent&)
{
    if (onDoubleClick) onDoubleClick();
    else { if (onDragStart) onDragStart(); setValue (defaultValue, true); }
}

void MiniBar::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    WheelSteps steps { wheelAccum, 8.0f };
    const int n = steps (w);
    wheelAccum = steps.accum;
    if (n == 0) return;
    if (onDragStart) onDragStart();
    setValue (value - n * (e.mods.isShiftDown() ? 0.002f : 0.01f), true);
}

// ---------------------------------------------------------------------------
float FaderMeter::dbToPos (float db)
{
    // (the same scale as the top bar's L / R: MeterScale.h)
    return meterDbToPos (db);
}
float FaderMeter::posToDb (float pos)
{
    pos = juce::jlimit (0.0f, 1.0f, pos);
    if (pos <= 0.003f) return -60.0f;
    if (pos < 0.25f) return -60.0f + 30.0f * pos / 0.25f;
    return -30.0f + 36.0f * (pos - 0.25f) / 0.75f;
}

juce::String FaderMeter::dbText (float db)
{
    if (db <= -59.9f) return "-INF";
    if (std::abs (db) < 0.05f) db = 0.0f;   // (NEW-066: never "-0.0")
    return (db > 0.04f ? "+" : "") + juce::String (db, 1);
}

void FaderMeter::setDb (float d, bool notify)
{
    d = juce::jlimit (-60.0f, 6.0f, d);
    if (std::abs (d) < 0.05f) d = 0.0f;
    if (d == db && ! notify) return;
    db = d;
    repaint();
    if (notify && onChange) onChange (d);
}

void FaderMeter::setLevels (float l, float r)
{
    const float oldL = levelL, oldR = levelR, oldHL = holdL, oldHR = holdR;
    meterFall (l, levelL, holdL, holdCountL);
    meterFall (r, levelR, holdR, holdCountR);
    if (oldL != levelL || oldR != levelR || oldHL != holdL || oldHR != holdR) repaint();
}

juce::Rectangle<float> FaderMeter::troughArea() const
{
    auto r = getLocalBounds().toFloat();
    if (polarFader())
    {
        // (PW.7, the approved strip: the scale 32 wide, the meters 42, the fader's channel between them; narrower in a narrow strip)
        const auto& T = modern::live(); const float sw = std::min (T.s (32), r.getWidth() * 0.24f), mw = std::min (T.s (42), r.getWidth() * 0.30f);
        const float cap = std::min (T.s (18), r.getHeight() * 0.12f);
        return r.withTrimmedLeft (sw).withTrimmedRight (mw).withSizeKeepingCentre (std::min (T.s (28) + 2.0f, r.getWidth() - sw - mw), r.getHeight() - cap * 2 - T.s (4));
    }
    return r.removeFromLeft (r.getWidth() * 0.5f).reduced (Theme::px, Theme::px * 3);
}
bool FaderMeter::polarFader() const { return modern::appliesTo (*this) && modern::live().polar(); }

void FaderMeter::paint (juce::Graphics& g)
{
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat();
    auto trough = troughArea();
    if (polarFader())
    {
        namespace P = modern::polar; const auto& T = modern::live();
        modern::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
        const float mw = std::min (T.s (42), r.getWidth() * 0.30f);
        auto yAt = [&] (float p) { return trough.getBottom() - trough.getHeight() * juce::jlimit (0.0f, 1.0f, p); };
        // the scale, each figure where the fader has it
        const auto sf = T.label (std::min (P::css (12), (trough.getX() - T.s (3)) / T.scale * 0.55f));
        float last = -1e6f;
        for (auto [d, w] : { std::pair<float, const char*> { 6.0f, "+6" }, { 0.0f, "0" }, { -6.0f, "-6" }, { -12.0f, "-12" }, { -24.0f, "-24" }, { -48.0f, "-48" }, { -60.0f, "-INF" } })
        {
            const float y = yAt (dbToPos (d)); if (y - last < sf.getHeight() * 0.72f) continue; last = y;
            if (sf.getHeight() < 8.5f) { g.setColour (P::col::of (0x5b6c7a)); g.fillRect (trough.getX() - 3.0f, std::round (y), 3.0f, 1.0f); continue; }   // (too narrow for figures: a mark)
            modern::paint::text (g, juce::String (w).replace ("-INF", juce::String::fromUTF8 ("\xe2\x88\x92\xe2\x88\x9e")).replace ("-", juce::String::fromUTF8 ("\xe2\x88\x92")), { 0.0f, y - T.s (8), std::min (T.s (32), r.getWidth() * 0.24f), T.s (16) }, sf, P::col::of (0xa2b3c1), juce::Justification::centredRight);
        }
        const float cw = std::min (T.s (28), trough.getWidth() - 2.0f), ch = cw * 36.0f / 28.0f, y = yAt (dbToPos (db));
        lastFit = cw / T.s (28); lastCapL = trough.getCentreX() - cw * 0.5f; lastCapR = lastCapL + cw; lastScaleR = std::min (T.s (32), r.getWidth() * 0.24f); lastMeterL = r.getRight() - mw;
        P::fader (g, trough.withSizeKeepingCentre (std::max (3.0f, T.s (4)), trough.getHeight() + ch * 0.6f), juce::Rectangle<float> (cw, ch).withCentre ({ trough.getCentreX(), y }), T, st);
        if (const float y0 = y + ch * 0.5f, y1 = trough.getBottom() + ch * 0.3f; y1 > y0) { g.setColour (P::col::of (0x28c3ec)); g.fillRect (juce::Rectangle<float> (std::max (1.5f, T.s (2)), y1 - y0).withCentre ({ trough.getCentreX(), (y0 + y1) * 0.5f })); }   // (PW.8 A: up to its cap)
        const auto mc = modColour.isTransparent() ? T.mod : modColour;
        if (modLo >= 0.0f)
        {
            // what moves it: its reach along the channel, in the source's colour, and where it is now
            const float x = trough.getCentreX() - cw * 0.5f - T.s (6), y0 = yAt (modHi), y1 = yAt (modLo), bw = T.s (5);
            g.setColour (mc); g.fillRoundedRectangle (x - bw * 0.5f, y0, bw, std::max (2.0f, y1 - y0), bw * 0.4f);
            if (modNow >= 0.0f) { g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillEllipse (juce::Rectangle<float> (T.s (9), T.s (9)).withCentre ({ x, yAt (modNow) })); g.setColour (mc.interpolatedWith (pc (0xffffffff), 0.6f)); g.fillEllipse (juce::Rectangle<float> (T.s (7), T.s (7)).withCentre ({ x, yAt (modNow) })); }
        }
        else if (modHandle) { g.setColour (mc.withAlpha (0.8f)); g.fillRoundedRectangle (juce::Rectangle<float> (T.s (4), T.s (16)).withCentre ({ trough.getCentreX() - cw * 0.5f - T.s (6), y }), T.s (2)); }
        auto m = r.removeFromRight (mw).withTop (trough.getY()).withBottom (trough.getBottom());
        auto lvl = [] (float g01) { return dbToPos (juce::Decibels::gainToDecibels (g01, -60.0f)); };
        if (stereo) { auto a = m.removeFromLeft (m.getWidth() * 0.5f - T.s (1)); m.removeFromLeft (T.s (2)); P::meter (g, a, T, lvl (levelL), lvl (holdL)); P::meter (g, m, T, lvl (levelR), lvl (holdR)); }
        else P::meter (g, m, T, lvl (std::max (levelL, levelR)), lvl (std::max (holdL, holdR)));
        return;
    }
    auto meter = r.withTrimmedLeft (r.getWidth() * 0.5f).reduced (px, px * 3);
    if (modern::appliesTo (*this))
    {
        // (Beta 2) the design system's fader (channel, dB marks, unity line, cap) beside a segmented meter per side, in the
        // track's meter colour; the same areas as before, so dragging and the hit area are unchanged
        namespace M = modern;
        const auto& T = M::live();
        M::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
        // (Mac feedback MF-002) the cap is 30 x 44 units: in a narrow strip (POLAR's ALL 16; 1-8 at 1024 x 700 too, by 7 px) it
        // reached over the meter, whose dark plate - painted after it - covered its right side, and it sat on the scale's marks.
        // Such a fader now ends a gap before the meter's plate and is drawn smaller as a whole (cap, channel and scale together;
        // the cap's proportions kept). Strips whose cap cleared the meter (1-8 and 9-16 from 1280 x 800) are drawn exactly as before
        auto fr = trough.expanded (px * 2.5f, px * 1.5f);
        const float fit = M::paint::faderFit (fr, T, meter.getX() - T.s (1.5f));
        lastFit = fit;
        M::paint::faderGeometry (fr, T, true, fit, lastScaleR, lastCapL, lastCapR);
        lastMeterL = meter.getX() - T.s (1.5f);
        M::paint::fader (g, fr, T, dbToPos (db), dbToPos (0.0f), st, true, fit);
        const auto col = meters::vu (track);
        auto lvl = [] (float g01) { return dbToPos (juce::Decibels::gainToDecibels (g01, -60.0f)); };
        if (stereo)
        {
            auto left = meter.removeFromLeft (meter.getWidth() * 0.5f - px * 0.4f);
            meter.removeFromLeft (px * 0.8f);
            M::paint::meter (g, left, T, lvl (levelL), lvl (holdL), col);
            M::paint::meter (g, meter, T, lvl (levelR), lvl (holdR), col);
        }
        else M::paint::meter (g, meter, T, lvl (std::max (levelL, levelR)), lvl (std::max (holdL, holdR)), col);
        // (MOD-V4 B) its VOLUME's modulation: the reach along the left edge, and the handle while the dock can drag it
        const auto mh = modHandleArea();
        const auto mc = modColour.isTransparent() ? T.mod : modColour;
        auto yAt = [&] (float p) { return trough.getBottom() - trough.getHeight() * juce::jlimit (0.0f, 1.0f, p); };
        if (modLo >= 0.0f)
        {
            const float y0 = yAt (modHi), y1 = yAt (modLo), bw = std::max (4.0f, px * 2.2f);
            g.setColour (mc.withAlpha (0.88f));
            g.fillRoundedRectangle (juce::Rectangle<float> (mh.getCentreX() - bw * 0.5f, y0, bw, std::max (px, y1 - y0)), bw * 0.4f);
            if (modNow >= 0.0f)
            {
                const auto m = juce::Rectangle<float> (bw * 1.7f, px * 1.8f).withCentre ({ mh.getCentreX(), yAt (modNow) });
                g.setColour (juce::Colours::black.withAlpha (0.7f)); g.fillRoundedRectangle (m.expanded (1.0f), px * 0.6f);
                g.setColour (pc (0xffffffff)); g.fillRoundedRectangle (m, px * 0.6f);
            }
        }
        if (modHandle && modLo < 0.0f)   // (once something moves it, the reach itself is what is dragged)
        {
            const float yc = yAt (dbToPos (db));
            auto h = juce::Rectangle<float> (mh.getWidth(), px * 5.0f).withCentre ({ mh.getCentreX(), yc });
            g.setColour (mc);
            g.fillRoundedRectangle (h, px * 1.2f);
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.setFont (T.label (std::min (h.getHeight() / T.scale * 0.7f, 10.0f)));
            g.drawFittedText ("M", h.toNearestInt(), juce::Justification::centred, 1);
        }
        if (const auto tag = (automated ? juce::String ("AUTO ") : juce::String()) + modTag; tag.isNotEmpty())
        {
            auto foot = getLocalBounds().toFloat().removeFromBottom (px * 5.0f);
            auto tf = T.label (px * 4.8f / T.scale);
            if (const float w = juce::GlyphArrangement::getStringWidth (tf, tag); w > foot.getWidth()) tf = T.label (std::max (px * 3.2f, px * 4.8f * foot.getWidth() / w) / T.scale);
            g.setColour (pc (0xe61b212b)); g.fillRect (foot);
            M::paint::text (g, tag, foot, tf, automated && modTag.isEmpty() ? pc (0xffffc45c) : mc, juce::Justification::centred);
        }
        return;
    }

    // scale ticks (0 dB marked) between the fader and the meter
    g.setColour (Theme::palFor (*this).ink);
    for (float d : { 6.0f, 0.0f, -6.0f, -12.0f, -24.0f, -40.0f })
    {
        const float y = trough.getBottom() - trough.getHeight() * dbToPos (d);
        g.fillRect (trough.getRight() + px * 0.5f, y - px * 0.25f, d == 0.0f ? px * 2.5f : px * 1.5f, std::max (1.0f, px * 0.5f));
    }

    // fader trough with a centre slot
    g.setColour (sk.bg);
    g.fillRect (trough);
    Theme::bevel (g, trough, false, std::max (1.0f, px * 0.5f), Theme::palFor (*this));
    g.setColour (sk.dim);
    g.fillRect (trough.withSizeKeepingCentre (px, trough.getHeight() - px * 2));

    // meter: one bar, or L and R
    g.setColour (sk.bg);
    g.fillRect (meter);
    auto drawBar = [&] (juce::Rectangle<float> bar, float lvl, float hold)
    {
        const float pos = dbToPos (juce::Decibels::gainToDecibels (lvl, -60.0f));
        const float hpos = dbToPos (juce::Decibels::gainToDecibels (hold, -60.0f));
        const float zero = dbToPos (0.0f);
        auto lit = bar.withTop (bar.getBottom() - bar.getHeight() * pos);
        g.setColour (meters::vu (track));
        g.fillRect (lit.withTop (std::max (lit.getY(), bar.getBottom() - bar.getHeight() * zero)));
        if (pos > zero)
        {
            g.setColour (sk.hot);
            g.fillRect (lit.withBottom (bar.getBottom() - bar.getHeight() * zero));
        }
        if (hold > 0.001f)
        {
            g.setColour (hpos > zero ? sk.hot : sk.text);
            g.fillRect (bar.getX(), bar.getBottom() - bar.getHeight() * hpos - px * 0.5f, bar.getWidth(), std::max (1.0f, px * 0.75f));
        }
    };
    auto inner = meter.reduced (px * 0.5f);
    if (stereo)
    {
        auto left = inner.removeFromLeft (inner.getWidth() * 0.5f - px * 0.25f);
        inner.removeFromLeft (px * 0.5f);
        drawBar (left, levelL, holdL);
        drawBar (inner, levelR, holdR);
    }
    else drawBar (inner, std::max (levelL, levelR), std::max (holdL, holdR));
    Theme::bevel (g, meter, false, std::max (1.0f, px * 0.5f), Theme::palFor (*this));

    // the fader cap
    const float capH = px * 6;
    const float y = trough.getBottom() - trough.getHeight() * dbToPos (db);
    auto cap = juce::Rectangle<float> (trough.getX() - px, y - capH * 0.5f, trough.getWidth() + px * 2, capH);
    g.setColour (Theme::palFor (*this).panel);
    g.fillRect (cap);
    Theme::bevel (g, cap, true, std::max (1.0f, px * 0.5f), Theme::palFor (*this));
    g.setColour (Theme::palFor (*this).ink);
    g.fillRect (cap.withSizeKeepingCentre (cap.getWidth() - px * 2, std::max (1.0f, px * 0.75f)));
}

juce::Rectangle<float> FaderMeter::modHandleArea() const
{
    const auto t = troughArea();
    return juce::Rectangle<float> (0.0f, t.getY(), std::max (Theme::px * 3.0f, t.getX() + Theme::px * 0.5f), t.getHeight());   // (the strip of the fader's left edge)
}

void FaderMeter::mouseDown (const juce::MouseEvent& e)
{
    // right-click: the meters' colour (never moves the fader)
    if (e.mods.isPopupMenu()) { if (onColourMenu) onColourMenu(); return; }
    modDragging = modHandle && onModDrag != nullptr && modHandleArea().contains (e.position);   // (MOD-V4 B: the handle - a depth, not the fader)
    modFirst = modDragging;
    if (modDragging) return;
    if (onDragStart) onDragStart();
    // clicking the trough away from the cap jumps the cap there; then drags are relative
    auto t = troughArea();
    const float capY = t.getBottom() - t.getHeight() * dbToPos (db);
    if (! e.mods.isShiftDown() && std::abs (e.position.y - capY) > Theme::px * 4 && t.expanded (Theme::px * 2, 0).contains (e.position))
        setDb (posToDb ((t.getBottom() - e.position.y) / std::max (1.0f, t.getHeight())), true);
    dragStartDb = db;
    DragReadout::show (*this, "VOL " + dbText (db));
}

void FaderMeter::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    if (modDragging)
    {
        const float total = (float) -e.getDistanceFromDragStartY() / (Theme::px * 75.0f) * (e.mods.isShiftDown() ? 0.1f : 1.0f);
        const juce::String said = onModDrag ? onModDrag (total, modFirst) : juce::String();
        modFirst = false;
        if (said.isNotEmpty()) DragReadout::show (*this, said);
        repaint();
        return;
    }
    auto t = troughArea();
    const float fine = e.mods.isShiftDown() ? 0.15f : 1.0f;
    const float pos = dbToPos (dragStartDb) - e.getDistanceFromDragStartY() / std::max (1.0f, t.getHeight()) * fine;
    setDb (posToDb (pos), true);
    DragReadout::show (*this, "VOL " + dbText (db));
}

void FaderMeter::mouseUp (const juce::MouseEvent&) { DragReadout::hide(); modDragging = false; }

void FaderMeter::mouseDoubleClick (const juce::MouseEvent&)
{
    if (onDragStart) onDragStart();
    setDb (0.0f, true);
}

void FaderMeter::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    WheelSteps steps { wheelAccum, 8.0f };
    const int n = steps (w);
    wheelAccum = steps.accum;
    if (n == 0) return;
    if (onDragStart) onDragStart();
    const float d = std::max (-60.0f, db);
    setDb (d <= -59.9f && n < 0 ? -40.0f : d - n * (e.mods.isShiftDown() ? 0.1f : 0.5f), true);
}

// ---------------------------------------------------------------------------
// One channel strip: a track, a return (SEND A / B) or the master
// right-click clipboards (strips and effects, within the app)
namespace
{
    ChannelStrip stripClip; bool haveStripClip = false;   // (an effect's: fxSlotClip, FxSlotMenu.h - shared with the instruments' FX rows)
}

class MixStrip : public juce::Component
{
public:
    // (owner testing corrections 22 Dec 2026, priority 2) Group: a subgroup's strip on the GROUPS view - the track strip's layout and keys
    enum class Kind { Track, Return, Master, Group };
    MixStrip (MixerPage& p, Kind k, int idx) : page (p), kind (k), index (idx)
    {
        nameBtn.setButtonText (kind == Kind::Track ? "TRK " + juce::String (idx + 1) : kind == Kind::Return ? juce::String ("SEND ") + (char) ('A' + idx)
                               : kind == Kind::Group ? "GROUP " + juce::String (idx + 1) : juce::String ("MASTER"));
        // (Production Workflow item 11, PG-030, POLAR) a track's name is the pattern's (one name for both): a click picks the track, a
        // double-click types its name here (EQ opens the channel); the other skins: a click opens the channel, as before
        nameBtn.onClick = [this]
        {
            if (kind != Kind::Track) return;
            if (namesShared()) page.selectTrack (index);
            else page.openChannel (index);
        };
        nameBtn.onDoubleClick = [this] { if (kind == Kind::Track && namesShared()) renameTrack(); else if (kind == Kind::Group) renameGroup(); };
        fader.track = kind == Kind::Track || kind == Kind::Group ? index : (kind == Kind::Return ? 5 + index : 3);
        fader.onColourMenu = [this]
        {
            // (MOD-V4 B) its VOLUME's modulation (the mixer bank), then the meters' colour
            std::vector<MenuItem> items;
            addBankItems (items, BankCtl::Volume);
            if (kind == Kind::Track) addTrackAutomationItems (items, 0);   // (MOD-V4 B: its VOLUME's lane too)
            juce::Component::SafePointer<MixStrip> safe (this);
            items.push_back ({ "VU METER COLOUR...", [safe] { if (safe && safe->page.onMeterColourMenu) safe->page.onMeterColourMenu(); } });
            showMenu (whoName() + " FADER", std::move (items));
        };
        eqBtn.onClick = [this] { page.openChannel (eqChannel()); refresh(); };   // (CP15 review: a group's, a return's, the master's EQ page too)
        // PICTURES: the channel's EQ curve drawn faintly behind EQ (flat: nothing)
        eqBtn.decorate = [this] (juce::Graphics& g, juce::Rectangle<float> r, const Theme::Palette& P)
        {
            const auto& eq = page.processor().song.mixer.eqOfChannel (eqChannel());
            if (! eq.anyOn()) return;
            const float dot = std::max (1.0f / Theme::deviceScale, Theme::snap (Theme::px * 0.5f));
            auto in = r.reduced (Theme::px * 1.5f, Theme::px * 1.0f);
            const int cols = std::max (2, (int) (in.getWidth() / dot));
            juce::RectangleList<float> line;
            float lastY = 0;
            for (int c = 0; c < cols; ++c)
            {
                const double hz = 20.0 * std::pow (1000.0, (double) c / (cols - 1));   // 20 Hz .. 20 kHz
                const float db = (float) juce::jlimit (-18.0, 18.0, prv::ChannelEqProcessor::responseDb (eq, hz, 48000.0));
                const float y = Theme::snap (in.getCentreY() - db / 18.0f * in.getHeight() * 0.5f);
                const float x = in.getX() + c * dot;
                if (c > 0 && std::abs (y - lastY) > dot) line.addWithoutMerging ({ x, std::min (y, lastY), dot, std::abs (y - lastY) });
                else line.addWithoutMerging ({ x, y, dot, dot });
                lastY = y;
            }
            g.setColour (Theme::skin.accentSel.interpolatedWith (P.pressed, 0.35f));
            g.fillRectList (line);
        };
        nameBtn.onRightClick = [this] { stripMenu(); };
        for (int k2 = 0; k2 < kChannelInserts; ++k2)
        {
            slotBtn[k2].onClick = [this, k2]
            {
                const int s = slotIndex (k2);
                page.clickInsert (s, juce::ModifierKeys::currentModifiers.isShiftDown());   // (PW6-C03)
            };
            slotBtn[k2].onRightClick = [this, k2] { slotMenu (slotIndex (k2)); };
            addAndMakeVisible (slotBtn[k2]);
        }
        // (mixer stage 6) where all 8 inserts don't fit: "+n" shows the rest in every strip (the faders give up the room) and LESS folds them
        moreBtn.onClick = [this]
        {
            // (PW.8 A, POLAR) COMPACT's key for inserts 4-8: this channel's eight slots, to open, fill or empty
            if (pol()) { page.openSlotChooser (slotIndex (0)); return; }
            page.setInsertsOpen (! page.insertsOpen());
        };   // (all the strips together: their faders stay level)
        addChildComponent (moreBtn);
        for (int s = 0; s < kSends; ++s)
        {
            setTip (&sendPt[s], juce::String ("SEND ") + (s == 0 ? "A" : "B") + ": TAKEN AFTER THE FADER (POST) OR BEFORE IT (PRE)");
            sendPt[s].onClick = [this, s]
            {
                // (PW.7) PRE / POST the fader, beside the send: a track's or a group's, one undo step
                const auto& m0 = page.processor().song.mixer; const bool pre = kind == Kind::Group ? ! m0.group[index].sendPre[s] : ! m0.ch[index].sendPre[s];
                page.edit (whoName() + " SEND " + (char) ('A' + s) + (pre ? " PRE-FADER" : " POST-FADER"), false, [this, s, pre] (MixerSettings& m) { if (kind == Kind::Group) m.group[index].sendPre[s] = pre; else m.ch[index].sendPre[s] = pre; });
                refresh();
            };
            addChildComponent (sendPt[s]);
            send[s].label = juce::String::charToString ((juce::juce_wchar) ('A' + s));
            send[s].onDragStart = [this, s]
            {
                // (CP18 review s2, rule 1) raising a send from zero adds a route: refused before anything changes when a group duck would then
                // dip twice or duck its own trigger
                sendBlocked[s] = page.sendRaiseRefused (kind == Kind::Group, index, s);
                if (sendBlocked[s]) return;
                page.processor().history.mixer (whoName() + " SEND " + (char) ('A' + s), true);
                if (kind == Kind::Group && page.onTouched) page.onTouched (kModGroupStripBase + index, 1 + s);   // (CP16 review s7: the AUTOMATION list picks it)
            };
            send[s].onChange = [this, s] (float v)
            {
                auto& proc = page.processor();
                if (sendBlocked[s] || (v > 0.0f && (kind == Kind::Group ? proc.song.mixer.group[index].send[s] : proc.song.mixer.ch[index].send[s]) <= 0.0f
                                       && page.sendRaiseRefused (kind == Kind::Group, index, s)))
                { send[s].setValue (0.0f); return; }
                const uint32_t mv = kind == Kind::Group ? proc.song.movedGroupSends() : 0u;   // (CP16 review s7: a send that can move is already a route)
                if (kind == Kind::Group && v > 0.0f && ! mixroute::sendEdge (proc.song.mixer, index, s, mv) && mixroute::wouldLoopSend (proc.song.mixer, index, s, mv))
                {
                    // (CP15 review s5) a group's send that would close a circle: refused, with the reason (it stays at zero)
                    send[s].setValue (0.0f);
                    if (page.onStatus) page.onStatus (juce::String ("NOT RAISED: RETURN ") + (char) ('A' + s) + " GOES INTO " + whoName() + " (OR FURTHER ON INTO IT) - A LOOP");
                    return;
                }
                proc.withLock ([&] { if (kind == Kind::Group) proc.song.mixer.group[index].send[s] = v; else proc.song.mixer.ch[index].send[s] = v; });
            };
            send[s].onDoubleClick = [this, s]
            {
                page.edit (whoName() + " SEND OFF", false, [this, s] (MixerSettings& m) { if (kind == Kind::Group) m.group[index].send[s] = 0.0f; else m.ch[index].send[s] = 0.0f; });
            };
            // (a group's send: right-click - PRE / POST its fader; a track's is set on its channel page, as before)
            send[s].onRightClick = [this, s]
            {
                std::vector<MenuItem> items;
                addBankItems (items, s == 0 ? BankCtl::SendA : BankCtl::SendB);   // (MOD-V4 B: the mixer bank)
                if (kind == Kind::Track) addTrackAutomationItems (items, 1 + s);
                if (kind == Kind::Group)
                {
                    // (CP16 review s7) PRE / POST its fader, and its automation: AUTOMATE and the lane's EDIT / BYPASS / CLEAR
                    const bool on = ! page.processor().song.mixer.group[index].sendPre[s];
                    juce::Component::SafePointer<MixStrip> safe (this);
                    items.push_back ({ on ? "MAKE IT PRE-FADER" : "MAKE IT POST-FADER", [safe, s, on]
                        { if (safe) safe->page.edit (safe->whoName() + " SEND " + (char) ('A' + s) + (on ? " PRE-FADER" : " POST-FADER"), false, [safe, s, on] (MixerSettings& m) { m.group[safe->index].sendPre[s] = on; }); } });
                    addAutomationItems (items, 1 + s, "AUTOMATE (DRAW ITS ENVELOPE)");
                }
                showMenu (whoName() + " SEND " + (char) ('A' + s), std::move (items));
            };
            if (kind == Kind::Track || kind == Kind::Group) addAndMakeVisible (send[s]);
        }
        pan.bipolar = true;
        pan.label = "PAN";
        pan.format = [this] (float v)
        {
            // (Production Workflow item 9) a moved track that kept its Paula channel says which side that is
            if (kind == Kind::Track && page.processor().song.trackPan[index] < 0)
                return page.processor().song.trackChannel[index] >= 0 ? juce::String (page.processor().song.autoSide (index) == 0 ? "AUTO L" : "AUTO R") : juce::String ("AUTO");
            return mixmap::panText (juce::roundToInt (v * 255.0f));
        };
        pan.onDragStart = [this]
        {
            auto& proc = page.processor();
            if (kind == Kind::Group && page.onTouched) page.onTouched (kModGroupStripBase + index, 3);   // (CP16 review s7)
            if (kind == Kind::Track) proc.history.settings ("TRACK " + juce::String (index + 1) + " PAN", true);
            else proc.history.mixer (whoName() + (kind == Kind::Group ? " BALANCE" : " PAN"), true);
            if (kind == Kind::Track && proc.song.trackPan[index] < 0) pan.setValue (128.0f / 255.0f);   // drag from the centre
        };
        pan.onChange = [this] (float v)
        {
            auto& proc = page.processor();
            int pv = juce::roundToInt (v * 255.0f);
            if (std::abs (pv - 128) <= 3) pv = 128;
            proc.withLock ([&] { if (kind == Kind::Track) proc.song.trackPan[index] = pv; else if (kind == Kind::Group) proc.song.mixer.group[index].pan = pv; else proc.song.mixer.ret[index].pan = pv; });
        };
        pan.onDoubleClick = [this]
        {
            auto& proc = page.processor();
            if (kind == Kind::Track)
            {
                proc.history.settings ("TRACK " + juce::String (index + 1) + " PAN AUTO");
                proc.withLock ([&] { proc.song.trackPan[index] = -1; });
            }
            else if (kind == Kind::Group) page.edit (whoName() + " BALANCE CENTRE", false, [this] (MixerSettings& m) { m.group[index].pan = 128; });
            else page.edit (juce::String ("SEND ") + (char) ('A' + index) + " PAN CENTRE", false, [this] (MixerSettings& m) { m.ret[index].pan = 128; });
            refresh();
        };
        pan.onRightClick = [this]
        {
            std::vector<MenuItem> items;
            addBankItems (items, BankCtl::Pan);   // (MOD-V4 B: the mixer bank)
            if (kind == Kind::Group) addAutomationItems (items, 3, "AUTOMATE ITS BALANCE (DRAW THE ENVELOPE)");   // (CP16 review s7) a group's BALANCE: its automation
            showMenu (whoName() + (kind == Kind::Track ? " PAN" : " BALANCE"), std::move (items));
        };
        if (kind != Kind::Master) addAndMakeVisible (pan);
        // (Production Workflow item 13, owner testing 22 Dec 2026) under PAN: the track's one destination - G1 .. G8 in two rows; lit: the
        // group it goes to; another: that one instead; the lit one again: back to the master; none lit: the master
        for (int g = 0; g < kGroups; ++g)
        {
            groupBtn[g].onClick = [this, g] { if (kind == Kind::Track) page.toggleTrackGroup (index, g); else if (kind == Kind::Group) page.toggleGroupDest (index, g); else if (kind == Kind::Return) page.toggleReturnDest (index, g); };
            setTip (&groupBtn[g], "GROUP " + juce::String (g + 1) + "\nClick: goes to this group (its one output - not a copy); again: back to the MASTER");   // (refresh names it)
            if (kind != Kind::Master) addAndMakeVisible (groupBtn[g]);   // (CP15 review s5: a return's too)
        }

        fader.stereo = kind != Kind::Track;   // (a group: stereo)
        addMouseListener (&picker, true);       // (PW.6: a press anywhere on a strip - the dock follows it)
        {
            auto takes = [this] (juce::Component& c, BankCtl what, const char* words)
            {
                setModTarget (c, [this, what, words] (juce::Point<float>) -> ModTargetRef
                {
                    const auto [t, p] = bankTarget (what);
                    return t < 0 ? ModTargetRef {} : ModTargetRef { t, p, whoName() + ": " + words, {} };
                });
            };
            takes (fader, BankCtl::Volume, "VOLUME"); takes (send[0], BankCtl::SendA, "SEND A"); takes (send[1], BankCtl::SendB, "SEND B"); takes (pan, BankCtl::Pan, kind == Kind::Track ? "PAN" : "BALANCE");
        }
        // (MOD-V4 D) the bars' feet: the dock source's depth on its SENDS / PAN-BALANCE (one merged undo step a drag)
        for (int s = 0; s < kSends; ++s)
            send[s].onModDrag = [this, s] (float total, bool first) -> juce::String
            {
                const auto [target, param] = bankTarget (s == 0 ? BankCtl::SendA : BankCtl::SendB);
                auto& pr = page.processor();
                std::string why;   // (a group's send that couldn't move without making a loop: refused here as its menu refuses it)
                if (target >= 0 && kind == Kind::Group && mixroute::movingSendRefused (pr.song.mixer, pr.song.movedGroupSends(), target, param, &why)) return "NOT MODULATED: " + juce::String (why);
                return target >= 0 ? ringDragBank (pr, target, param, whoName() + (s == 0 ? ": SEND A" : ": SEND B"), total, first) : juce::String();
            };
        pan.onModDrag = [this] (float total, bool first) -> juce::String
        {
            const auto [target, param] = bankTarget (BankCtl::Pan);
            return target >= 0 ? ringDragBank (page.processor(), target, param, whoName() + (kind == Kind::Track ? ": PAN" : ": BALANCE"), total, first) : juce::String();
        };
        fader.onModDrag = [this] (float total, bool first) -> juce::String   // (MOD-V4 B: the handle - the dock source's depth on its VOLUME)
        {
            const auto [target, param] = bankTarget (BankCtl::Volume);
            return target >= 0 ? ringDragBank (page.processor(), target, param, whoName() + ": VOLUME", total, first) : juce::String();
        };
        fader.onDragStart = [this]
        {
            page.processor().history.mixer (nameBtn.getButtonText() + " FADER", true);
            if (kind == Kind::Group && page.onTouched) page.onTouched (kModGroupStripBase + index, 0);   // (CP16 review s7)
        };
        if (kind == Kind::Group)
            fader.onColourMenu = [this]
            {
                // (CP16 review s7) a group's fader: its modulation (MOD-V4 B) and automation, then the meters' colour (as every strip's right-click)
                std::vector<MenuItem> items;
                addBankItems (items, BankCtl::Volume);
                addAutomationItems (items, 0, "AUTOMATE ITS VOLUME (DRAW THE ENVELOPE)");
                juce::Component::SafePointer<MixStrip> safe (this);
                items.push_back ({ "VU METER COLOUR...", [safe] { if (safe && safe->page.onMeterColourMenu) safe->page.onMeterColourMenu(); } });
                showMenu (whoName() + " FADER", std::move (items));
            };
        fader.onChange = [this] (float d)
        {
            auto& proc = page.processor();
            proc.withLock ([&]
            {
                auto& m = proc.song.mixer;
                if (kind == Kind::Track) m.ch[index].volumeDb = d;
                else if (kind == Kind::Group) m.group[index].volumeDb = d;
                else if (kind == Kind::Return) m.ret[index].volumeDb = d;
                else m.master.volumeDb = d;
            });
            repaint (dbArea.toNearestInt());
        };
        addAndMakeVisible (fader);

        muteBtn.onClick = [this]
        {
            if (kind == Kind::Track) page.toggleMute (index);
            else if (kind == Kind::Group)
                page.edit (whoName() + (page.processor().song.mixer.group[index].mute ? " UNMUTED" : " MUTED"), false, [this] (MixerSettings& m) { m.group[index].mute = ! m.group[index].mute; });
            else if (kind == Kind::Return)
                page.edit (juce::String ("SEND ") + (char) ('A' + index) + " MUTE", false, [this] (MixerSettings& m) { m.ret[index].mute = ! m.ret[index].mute; });
            refresh();
        };
        soloBtn.onClick = [this]
        {
            if (kind != Kind::Group) { page.toggleSolo (index); return; }
            // (mixer stage 9) a group's SOLO: the tracks reaching it heard; CMD / CTRL adds or removes it
            auto& proc = page.processor();
            proc.muteSolo.toggleGroupSolo (index, juce::ModifierKeys::currentModifiers.isCommandDown() || juce::ModifierKeys::currentModifiers.isCtrlDown());
            proc.applyMuteSolo();
            page.refresh();
        };
        addAndMakeVisible (nameBtn);
        addAndMakeVisible (eqBtn);   // (CP15 review s3 / s8: every strip has its EQ)
        if (kind == Kind::Track || kind == Kind::Group) addAndMakeVisible (soloBtn);
        if (kind != Kind::Master) addAndMakeVisible (muteBtn);   // (a group's too)

        // (Beta 2, workstream B) tooltips - shown under MUTATOR / POLAR and their HERITAGE skins only (Tooltips.h)
        const juce::String who = kind == Kind::Track ? "TRACK " + juce::String (index + 1) : kind == Kind::Return ? juce::String ("SEND ") + (char) ('A' + index) + " RETURN"
                                 : kind == Kind::Group ? "GROUP " + juce::String (index + 1) : juce::String ("MASTER");
        if (kind == Kind::Group)
        {
            setTip (&nameBtn, who + "\nDouble-click: type its name.  Right-click: reset the strip");
            for (int s2 = 0; s2 < kSends; ++s2)
                setTip (&send[s2], who + juce::String (" SEND ") + (char) ('A' + s2) + "\nHow much goes to the SEND " + (char) ('A' + s2)
                                   + " bus.  Drag to change, double-click: off, right-click: PRE / POST its fader (P: pre)");
            setTip (&pan, who + " BALANCE\nDrag to place it.  Double-click: centre");
            setTip (&muteBtn, who + " MUTE");
            setTip (&soloBtn, who + " SOLO\nClick: the tracks reaching this group alone (again: no solo). CMD / CTRL-click: add it to the soloed ones");
            for (int k2 = 0; k2 < kChannelInserts; ++k2)
                setTip (&slotBtn[k2], who + " INSERT " + juce::String (k2 + 1) + "\nClick: empty - choose an effect; a built-in - its controls; a plug-in - its own window.\nSHIFT-click: its page here - its dials and modulation.\nRight-click: open, BYPASS, copy / paste, replace, clear");
            setTip (&fader, who + " LEVEL (dB)\nDrag the fader");
            setTip (&moreBtn, who + " - MORE INSERTS\nClick: show all 8 inserts in every strip (the faders get shorter); LESS folds them again");
            setTip (&eqBtn, who + " EQ\nClick: open its EQ page (lit: its EQ is heard)");   // (CP15 review s4)
            return;
        }
        setTip (&nameBtn, who + (kind == Kind::Track ? (namesShared() ? "\nClick: pick the track. Double-click: type its name (the pattern's header shows it too). EQ opens the channel.\n"
                                                                  : "\nClick: open its channel (EQ, inserts, sends, fader, automation).\n") : "\n")
                          + "Right-click: copy / paste / reset the strip" + (kind == Kind::Track ? juce::String (", open the channel") : juce::String()));
        setTip (&eqBtn, who + (kind == Kind::Track ? " EQ\nClick: open the channel and its EQ curve (drawn faintly here when not flat)" : " EQ\nClick: open its EQ page (its curve drawn faintly here when not flat)"));
        setTip (&moreBtn, who + " - MORE INSERTS\nClick: show all 8 inserts in every strip (the faders get shorter); LESS folds them again.\nLit: an effect is in one of this strip's hidden ones");
        for (int k2 = 0; k2 < kChannelInserts; ++k2)
            setTip (&slotBtn[k2], who + " INSERT " + juce::String (k2 + 1) + "\nClick: empty - choose an effect; a built-in - its controls; a plug-in - its own window.\nSHIFT-click: its page here - its dials and modulation.\nRight-click: open, BYPASS, copy / paste, replace, clear");
        for (int s2 = 0; s2 < kSends; ++s2)
            setTip (&send[s2], who + juce::String (" SEND ") + (char) ('A' + s2) + "\nHow much goes to the SEND " + (char) ('A' + s2) + " bus.  Drag to change, double-click: off");
        setTip (&pan, who + " PAN\nDrag to place it." + (kind == Kind::Track ? juce::String ("  AUTO: the song's own panning (the Amiga channel layout and its commands).  Double-click: AUTO") : juce::String()));
        setTip (&fader, who + " LEVEL (dB)\nDrag the fader.  The meter beside it: right-click for meter colours");
        setTip (&muteBtn, who + " MUTE");
        setTip (&soloBtn, who + " SOLO\nClick: this track alone (again: no solo). CMD / CTRL-click: add it to (or take it from) the soloed ones.\nIts groups and the master stay heard; the MUTEs come back as they were");
    }

    int slotIndex (int k) const
    {
        return kind == Kind::Track ? trackSlot (index, k) : kind == Kind::Return ? returnSlot (index, k) : kind == Kind::Group ? groupSlot (index, k) : masterSlot (k);
    }

    float currentDb() const
    {
        const auto& m = page.processor().song.mixer;
        return kind == Kind::Track ? m.ch[index].volumeDb : kind == Kind::Return ? m.ret[index].volumeDb : kind == Kind::Group ? m.group[index].volumeDb : m.master.volumeDb;
    }
    // (CP15 review) this strip's EQ page: a track's channel, a group's, a return's, the master's
    int eqChannel() const { return kind == Kind::Track ? index : kind == Kind::Group ? kEqChannelGroup0 + index : kind == Kind::Return ? kEqChannelReturn0 + index : kEqChannelMaster; }
    juce::String whoName() const
    {
        return kind == Kind::Track ? "TRACK " + juce::String (index + 1) : kind == Kind::Return ? juce::String ("SEND ") + (char) ('A' + index)
               : kind == Kind::Group ? "GROUP " + juce::String (index + 1) : juce::String ("MASTER");
    }
    // (GROUPS view) a group's name, typed in place - double-click
    void renameGroup()
    {
        auto& proc = page.processor();
        juce::Component::SafePointer<MixStrip> safe (this);
        const int g = index;
        openInlineEdit (nameEdit, *this, nameBtn.getBounds().withWidth (std::max (nameBtn.getWidth(), (int) modern::live().s (90))).constrainedWithin (getLocalBounds()),
                        juce::String (proc.song.mixer.group[g].name), 24, [safe, g] (const juce::String& typed)
        {
            if (safe == nullptr) return;
            safe->page.renameGroupStrip (g, typed);
        });
    }

    // (item 11) POLAR: the name key shows the track's own name and renames it
    bool namesShared() const { return kind == Kind::Track && modern::appliesTo (page) && modern::live().polar(); }
    void renameTrack()
    {
        auto& proc = page.processor();
        juce::Component::SafePointer<MixStrip> safe (this);
        const int track = index;
        openInlineEdit (nameEdit, *this, nameBtn.getBounds().withWidth (std::max (nameBtn.getWidth(), (int) modern::live().s (90))).constrainedWithin (getLocalBounds()),
                        juce::String (proc.song.trackNames[(size_t) track]), 16, [safe, track] (const juce::String& typed)
        {
            if (safe == nullptr) return;
            auto& pr = safe->page.processor();
            if (typed.toStdString() != pr.song.trackNames[(size_t) track])
            {
                const bool first = ! pr.song.hasTrackNames() && typed.isNotEmpty();
                pr.history.settings ("TRACK " + juce::String (track + 1) + " NAME");
                pr.withLock ([&] { pr.song.trackNames[(size_t) track] = typed.toStdString(); });
                if (safe->page.onStatus)
                    safe->page.onStatus (typed.isEmpty() ? "TRACK " + juce::String (track + 1) + ": ITS NAME REMOVED (THE PATTERN'S HEADER TOO)"
                                         : "TRACK " + juce::String (track + 1) + " IS NOW \"" + typed + "\" - IN THE MIXER AND THE PATTERN"
                                           + (first ? juce::String (" - A SONG WITH TRACK NAMES IS SAVED IN A NEWER FORMAT: ONCE SAVED IT WON'T OPEN IN BETA 1 OR BETA 2") : juce::String()));
                if (safe->page.onTrackNamesChanged) safe->page.onTrackNamesChanged();
            }
            safe->refresh();
        });
    }
    void refresh()
    {
        auto& proc = page.processor();
        const auto& m = proc.song.mixer;
        if (pol() && kind != Kind::Return && kind != Kind::Master)
            for (int s = 0; s < kSends; ++s) { const bool pre = kind == Kind::Group ? m.group[index].sendPre[s] : m.ch[index].sendPre[s]; sendPt[s].setButtonText (pre ? "PRE" : "POST"); sendPt[s].setToggleState (pre, juce::dontSendNotification); }
        if (kind == Kind::Group)
        {
            const auto& gs = m.group[index];
            const auto want = gs.name.empty() ? "GROUP " + juce::String (index + 1) : juce::String (gs.name).toUpperCase();
            if (nameBtn.getButtonText() != want) { nameBtn.setButtonText (want); resized(); }
            for (int s = 0; s < kSends; ++s)
            {
                send[s].label = juce::String::charToString ((juce::juce_wchar) ('A' + s));
                send[s].suffix = sendPt[s].isVisible() ? "" : gs.sendPre[s] ? "PRE" : "POST";   // (CP16 review s4: PRE / POST in words where it fits)
                send[s].shortLabel = send[s].label + (gs.sendPre[s] ? "P" : "");
                send[s].setValue (gs.send[s]);
                send[s].repaint();
            }
            pan.showFill = true;
            pan.label = "BAL";
            pan.setValue (gs.pan / 255.0f);
            pan.repaint();
            muteBtn.setToggleState (gs.mute, juce::dontSendNotification);
            soloBtn.setToggleState (proc.muteSolo.groupSolo[index], juce::dontSendNotification);
            // its destination: the master (none lit) or one group - never itself (greyed), nor one that would route back into it
            for (int g = 0; g < kGroups; ++g)
            {
                const bool on = gs.dest == g + 1, self = g == index;
                const bool loops = ! self && mixroute::wouldLoop (m, index, g + 1, proc.song.movedGroupSends());   // (CP16 review s7: sends that can move count)
                groupBtn[g].setToggleState (on, juce::dontSendNotification);
                groupBtn[g].setEnabled (! self && ! loops);
                const auto& nm = m.group[g].name;
                const juce::String tip = self ? "GROUP " + juce::String (g + 1) + "\nA group can't go to itself"
                                       : loops ? "GROUP " + juce::String (g + 1) + (nm.empty() ? juce::String() : ": " + juce::String (nm).toUpperCase()) + "\nNot here: it already goes into this group (a loop)"
                                       : "GROUP " + juce::String (g + 1) + (nm.empty() ? juce::String() : ": " + juce::String (nm).toUpperCase())
                                         + (on ? "\nThis group goes here.  Click: back to the MASTER" : "\nClick: this group goes here (its one output)");
                if (groupBtn[g].getProperties()["prvTip"].toString() != tip) setTip (&groupBtn[g], tip);
            }
        }
        if (kind == Kind::Track)
        {
            const auto own = juce::String (proc.song.trackNames[(size_t) index]);
            const auto want = namesShared() && own.isNotEmpty() ? own.toUpperCase() : "TRK " + juce::String (index + 1);
            if (nameBtn.getButtonText() != want) { nameBtn.setButtonText (want); resized(); }
        }
        for (int k = 0; k < kChannelInserts; ++k)
        {
            const auto& s = m.slot (slotIndex (k));
            setSlotBadge (slotBtn[k], fxSlotBadge (proc.song, slotIndex (k)));
            juce::String t = fxShortName (s.type);
            if (pol() && s.type != FxType::None && s.type != FxType::Plugin)
                if (const auto full = juce::String (fxName (s.type)).toUpperCase(); modern::polar::wordsW (modern::live(), full, 13) <= (float) slotBtn[k].getWidth() - modern::live().s (8)) t = full;   // (PW.7: its whole name where the strip has the room)
            if (s.type == FxType::Plugin)
            {
                // the plug-in's name, cut to fit; "!" when it isn't loaded
                t = (page.processor().pluginLoaded (slotIndex (k)) ? juce::String() : juce::String ("!")) + juce::String (s.pluginName);
                const int fit = pol() ? 40 : std::max (3, (int) ((slotBtn[k].getWidth() - Theme::px * 4) / (Theme::px * PixelFont::kCellW)));
                if (t.length() > fit) t = t.substring (0, fit);
            }
            slotBtn[k].setButtonText (t);
            slotBtn[k].setAlpha (s.type != FxType::None && s.bypass ? 0.45f : 1.0f);
            slotBtn[k].setToggleState (s.active(), juce::dontSendNotification);
        }
        showOverflow();
        if (! pol() && shownSlots < kChannelInserts)
        {
            int hiddenFx = 0;
            for (int k = shownSlots; k < kChannelInserts; ++k) hiddenFx += m.slot (slotIndex (k)).type != FxType::None;
            moreBtn.setButtonText (expanded ? "LESS" : "+" + juce::String (kChannelInserts - shownSlots) + (hiddenFx > 0 ? " (" + juce::String (hiddenFx) + ")" : juce::String()));
            moreBtn.setToggleState (! expanded && hiddenFx > 0, juce::dontSendNotification);
        }
        if (kind == Kind::Track)
        {
            const auto& c = m.ch[index];
            eqBtn.setToggleState (c.eq.heard(), juce::dontSendNotification);   // (item 40: a bypassed EQ unlit)
            // markers for the track's automation knobs
            const bool ka = m.trackAuto[index][0].valid(), kb = m.trackAuto[index][1].valid();
            eqBtn.setButtonText (juce::String ("EQ") + (ka || kb ? "  " : "") + (ka ? "A" : "") + (kb ? "B" : ""));
            for (int s = 0; s < kSends; ++s)
            {
                send[s].label = juce::String::charToString ((juce::juce_wchar) ('A' + s));
                send[s].suffix = sendPt[s].isVisible() ? "" : c.sendPre[s] ? "PRE" : "POST";
                send[s].shortLabel = send[s].label + (c.sendPre[s] ? "P" : "");
                send[s].setValue (c.send[s]);
                send[s].repaint();
            }
            for (int g = 0; g < kGroups; ++g)
            {
                const bool on = m.trackDest[index] == g + 1;
                groupBtn[g].setToggleState (on, juce::dontSendNotification);
                const auto& nm = m.group[g].name;
                const juce::String tip = "GROUP " + juce::String (g + 1) + (nm.empty() ? juce::String() : ": " + juce::String (nm).toUpperCase())
                                         + (on ? "\nTRACK " + juce::String (index + 1) + " GOES HERE - its only output (not a copy).\nClick: back to the MASTER"
                                               : "\nClick: TRACK " + juce::String (index + 1) + " goes here instead of "
                                                 + (m.trackDest[index] > 0 ? "GROUP " + juce::String (m.trackDest[index]) : juce::String ("the MASTER")) + " (its only output - not a copy)");
                if (groupBtn[g].getProperties()["prvTip"].toString() != tip) setTip (&groupBtn[g], tip);
            }
            const int p = proc.song.trackPan[index];
            pan.showFill = p >= 0;
            pan.setValue (p < 0 ? 128.0f / 255.0f : p / 255.0f);
            pan.repaint();
        }
        else if (kind == Kind::Return)
        {
            pan.setValue (m.ret[index].pan / 255.0f);
            muteBtn.setToggleState (m.ret[index].mute, juce::dontSendNotification);
            // (CP15 review s5) its destination: the master (none lit) or one group - never one that sends back into it (greyed, with why)
            const auto& rs = m.ret[index];
            for (int g = 0; g < kGroups; ++g)
            {
                const bool on = rs.dest == g + 1;
                const bool loops = ! on && mixroute::wouldLoopReturn (m, index, g + 1, proc.song.movedGroupSends());
                groupBtn[g].setToggleState (on, juce::dontSendNotification);
                groupBtn[g].setEnabled (! loops);
                const auto& nm = m.group[g].name;
                const juce::String gname = "GROUP " + juce::String (g + 1) + (nm.empty() ? juce::String() : ": " + juce::String (nm).toUpperCase());
                const juce::String tip = loops ? gname + "\nNot here: it sends to SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + index)) + " (directly or further on) - a loop"
                                       : gname + (on ? "\nSEND " + juce::String::charToString ((juce::juce_wchar) ('A' + index)) + "'S RETURN GOES HERE - its only output (not a copy).\nClick: back to the MASTER"
                                                     : "\nClick: the return goes here instead of " + (rs.dest > 0 ? "GROUP " + juce::String (rs.dest) : juce::String ("the MASTER")) + " (its only output - not a copy)");
                if (groupBtn[g].getProperties()["prvTip"].toString() != tip) setTip (&groupBtn[g], tip);
            }
        }
        if (kind != Kind::Track) eqBtn.setToggleState (m.eqOfChannel (eqChannel()).heard(), juce::dontSendNotification);   // (CP15 review: its EQ in use)
        fader.setDb (currentDb());
        fader.colour = kind == Kind::Track || kind == Kind::Group ? Theme::skin.track[index] : Theme::skin.track[kind == Kind::Return ? 5 + index : 3];
        refreshMutes();
        repaint();
    }

    void refreshMutes()
    {
        if (kind == Kind::Group) { soloBtn.setToggleState (page.processor().muteSolo.groupSolo[index], juce::dontSendNotification); return; }
        if (kind != Kind::Track) return;
        const auto& ms = page.processor().muteSolo;   // (mixer stage 9: the user's own MUTE and SOLO)
        const bool muted = ms.trackMute[index], solo = ms.trackSolo[index];
        if (muteBtn.getToggleState() != muted) muteBtn.setToggleState (muted, juce::dontSendNotification);
        if (soloBtn.getToggleState() != solo) soloBtn.setToggleState (solo, juce::dontSendNotification);
    }

    void tick()
    {
        // (stages 10 / 11) the shared meters, heard now: a track after its strip (as the pattern's track meter), a return after its fader,
        // the output after everything
        const auto& hm = page.heardMeters();
        const int pt = page.meterPoint();   // (item 39: POST / PRE FADER / INPUT)
        if (kind == Kind::Track)
        {
            const float lvl = index < kMaxTracks ? (pt == 1 ? hm.trackPre[index] : pt == 2 ? hm.trackIn[index] : hm.track[index]) : 0.0f;
            fader.setLevels (lvl, lvl);
            refreshMutes();
            // (item 39) an overload at the strip's INPUT (before its EQ, inserts and fader) shown apart from one at its output: "IN" for 2 s
            const bool was = inOver > 0;
            if (index < kMaxTracks && hm.trackIn[index] > 1.0f) inOver = 120; else if (inOver > 0) --inOver;
            if (was != (inOver > 0)) repaint (dbArea.toNearestInt().expanded (2));
        }
        else if (kind == Kind::Return)
        {
            const float lvl = pt == 1 ? hm.retPre[index] : pt == 2 ? hm.retIn[index] : hm.ret[index];
            fader.setLevels (lvl, lvl);
        }
        else if (kind == Kind::Group) { const float lvl = pt == 1 ? hm.groupPre[index] : pt == 2 ? hm.groupIn[index] : hm.group[index]; fader.setLevels (lvl, lvl); refreshMutes(); }
        else if (page.outputMeter) fader.show (page.outputMeter());
        else fader.setLevels (hm.outL, hm.outR);
        // (MOD-V4 B) its VOLUME's modulation (the mixer bank): the reach beside the fader, the handle while the dock shows the mixer bank
        {
            const auto [target, param] = bankTarget (BankCtl::Volume);
            const auto br = target >= 0 ? bankReach (page.processor(), target, param) : BankReach {};
            const bool handle = target >= 0 && dockSourceHook() && dockSourceHook() (bankFor (bankTarget (BankCtl::Volume).first)) >= 0;
            if (! br.any) fader.setMod (-1.0f, -1.0f, handle, -1.0f);
            else
            {
                auto pos = [this] (float v) { return FaderMeter::dbToPos (fader.db + juce::Decibels::gainToDecibels (std::max (1.0e-5f, 1.0f + v), -100.0f)); };
                fader.setMod (pos (br.lo), pos (br.hi), handle, modulationMoves (page.processor(), bankFor (target)) ? pos (br.now) : -1.0f);
            }
        }
        // (MOD-V4 D) its SENDS' and PAN / BALANCE's: the reach along each bar's foot, the marker where the sources have it now, the handle
        tickBarMods();
    }
    struct Picker : juce::MouseListener { MixStrip& s; explicit Picker (MixStrip& x) : s (x) {} void mouseDown (const juce::MouseEvent&) override { s.page.pickStrip (s.eqChannel()); if (dockFollowHook()) dockFollowHook() (s.modBank()); } } picker { *this };
    int modBank() const { return bankFor (bankTarget (BankCtl::Volume).first); }
    void tickBarMods()
    {
        auto dress = [&] (auto& c, BankCtl what)
        {
            const auto [t, p] = bankTarget (what);
            if (t < 0) return;
            const auto on = allRoutesOn (page.processor().song, t, p);
            const auto tag = routeTagText (page.processor().song, t, p);
            const auto col = on.empty() ? juce::Colour (0x00000000) : bankSourceColour (on.front().source);
            const bool isAuto = automatedNow (page.processor(), t, p);
            if (c.modTag != tag || c.modColour != col || c.automated != isAuto) { c.modTag = tag; c.modColour = col; c.automated = isAuto; c.repaint(); }
        };
        dress (send[0], BankCtl::SendA); dress (send[1], BankCtl::SendB); dress (pan, BankCtl::Pan); dress (fader, BankCtl::Volume);
        const bool handleOk = dockSourceHook() && dockSourceHook() (bankFor (bankTarget (BankCtl::Volume).first)) >= 0;
        auto one = [&] (MiniBar& bar, BankCtl c)
        {
            const auto [target, param] = bankTarget (c);
            if (target < 0 || ! bar.isVisible()) { bar.setMod (-1.0f, -1.0f, -1.0f, false); return; }
            const auto br = bankReach (page.processor(), target, param);
            const bool handle = handleOk;
            if (! br.any) { bar.setMod (-1.0f, -1.0f, -1.0f, handle); return; }
            if (c == BankCtl::Pan)
            {
                // an offset on the balance: a track's and a return's in -1 .. 1 (half the bar each way), a group's in bar positions
                const float k = kind == Kind::Group ? 1.0f : 0.5f;
                bar.setMod (bar.value + br.lo * k, bar.value + br.hi * k, bar.value + br.now * k, handle);
            }
            else bar.setMod (bar.value * std::max (0.0f, 1.0f + br.lo), bar.value * std::max (0.0f, 1.0f + br.hi), bar.value * std::max (0.0f, 1.0f + br.now), handle);   // (a multiplier)
        };
        one (send[0], BankCtl::SendA); one (send[1], BankCtl::SendB); one (pan, BankCtl::Pan);
        if (pol() && fader.modTag + (fader.automated ? "A" : "") != tagShown) { tagShown = fader.modTag + (fader.automated ? "A" : ""); repaint (tagArea.getSmallestIntegerContainer()); }
    }

    // (item 39) a diagnostic metering point, named on the meter itself: PRE (before the fader) or INPUT (before EQ and inserts)
    void paintOverChildren (juce::Graphics& g) override
    {
        const int pt = page.meterPoint();
        if (pt == 0 || kind == Kind::Master) return;
        const float px = Theme::px;
        auto r = fader.getBounds().toFloat().removeFromTop (px * 7.0f).reduced (px * 0.5f, 0.0f);
        const juce::String t = pt == 1 ? "PRE" : "INPUT";
        g.setColour (pc (0xcc101418));
        g.fillRoundedRectangle (r.withSizeKeepingCentre (std::min (r.getWidth(), px * (pt == 1 ? 13.0f : 20.0f)), r.getHeight()), px);
        if (modern::appliesTo (*this))
        {
            const auto& T = modern::live();
            modern::paint::text (g, t, r, T.label (std::min (r.getHeight() / T.scale * 0.85f, 15.0f)), pc (0xffe0a030), juce::Justification::centred);
        }
        else PixelFont::drawCentred (g, t, r, px * 0.8f, pc (0xffe0a030));
    }

    void paint (juce::Graphics& g) override
    {
        const auto& sk = Theme::skin;
        const float px = Theme::px;
        auto r = getLocalBounds().toFloat();
        if (modern::appliesTo (*this))
        {
            // (Beta 2) a strip on a plate: the track's colour along its top, the dB readout in a screen, spare rows' words quiet
            namespace M = modern;
            const auto& T = M::live();
            if (T.polar())
            {
                namespace P = M::polar;
                const bool on = page.pickedStrip() == eqChannel(); const float rad = T.s (4);
                g.setGradientFill (juce::ColourGradient (P::col::of (0x26303b), 0, 0, P::col::of (0x1b242f), r.getWidth() * 0.35f, r.getHeight(), false)); g.fillRoundedRectangle (r.reduced (0.5f), rad);
                g.setColour (P::col::of (on ? 0x39d0f2 : 0x44636d)); g.drawRoundedRectangle (r.reduced (on ? 1.0f : 0.5f), rad, on ? 2.0f : 1.0f);
                g.setColour (inkOf()); g.fillRect (r.withHeight (T.s (3)));
                g.setColour (P::col::of (0x111a24)); g.fillRoundedRectangle (dbArea, T.s (3));
                const auto level = currentDb() <= -59.9f ? juce::String::fromUTF8 ("\xe2\x88\x92\xe2\x88\x9e dB") : FaderMeter::dbText (currentDb()) + " dB";
                M::paint::text (g, level, dbArea, T.label (std::min ({ P::css (18), dbArea.getHeight() / T.scale * 0.76f, dbArea.getWidth() / T.scale * 0.30f })), P::col::of (0x59cbed), juce::Justification::centred);
                if (inOver > 0) paintKeyBadge (g, dbArea, "IN", pc (0xffe03a3a));
                if (! destArea.isEmpty()) M::paint::textFit (g, destWords(), destArea, T, false, P::col::of (0xa4b2be), juce::Justification::centred, T.s (P::css (10)));
                if (! spacerArea.isEmpty()) { g.setColour (P::col::of (0x39414b)); g.fillRoundedRectangle (spacerArea, T.s (3)); g.setColour (P::col::of (0x47505a)); g.drawRoundedRectangle (spacerArea.reduced (0.5f), T.s (3), 1.0f); }
                if (fader.modTag.isNotEmpty() || fader.automated)
                {
                    const auto tag = (fader.automated ? juce::String ("AUTO") + (fader.modTag.isNotEmpty() ? "  " : "") : juce::String()) + fader.modTag;
                    M::paint::textFit (g, tag, tagArea, T, false, fader.modTag.isEmpty() ? pc (0xffffc45c) : fader.modColour.isTransparent() ? T.mod : fader.modColour, juce::Justification::centred, T.s (P::css (11)));
                }
                return;
            }
            M::paint::plate (g, r, T);
            g.setColour (fader.colour);
            g.fillRoundedRectangle (r.reduced (px * 1.5f, 0).withHeight (px * 1.2f).translated (0, px * 0.6f), px * 0.6f);
            M::paint::well (g, dbArea, T, true);
            M::paint::text (g, FaderMeter::dbText (currentDb()), dbArea, T.mono (juce::jlimit (8.0f, 18.0f, (dbArea.getHeight() - T.s (4)) / T.scale)), T.accent,   // (CP16 review s4: as large as its row holds)
                          
                            juce::Justification::centred);
            if (inOver > 0) paintKeyBadge (g, dbArea, "IN", pc (0xffe03a3a));   // (item 39: the channel's input overloaded)
            for (auto& [area, text] : spare)
                M::paint::text (g, T.caps (text), area, T.labelLight (px * 6.5f), T.muted, juce::Justification::centred, T.letterSpacing);
            return;
        }
        g.setColour (Theme::palFor (*this).panel);
        g.fillRect (r);
        Theme::bevel (g, r, true, std::max (1.0f, px * 0.5f), Theme::palFor (*this));
        // colour bar along the top
        g.setColour (fader.colour);
        g.fillRect (r.reduced (px).removeFromTop (px * 2));
        g.setColour (sk.text);
        // dB readout
        g.setColour (sk.bg);
        g.fillRect (dbArea);
        PixelFont::drawCentred (g, FaderMeter::dbText (currentDb()), dbArea, px, sk.text);
        Theme::bevel (g, dbArea, false, std::max (1.0f, px * 0.5f), Theme::palFor (*this));
        // labels in the rows a return / the master don't use
        for (auto& [area, text] : spare)
            PixelFont::drawCentred (g, text, area, px, Theme::palFor (*this).faint);
    }

    // right-click on the strip's name: COPY / PASTE / RESET
    void stripMenu()
    {
        auto& proc = page.processor();
        const juce::String who = whoName();
        juce::Component::SafePointer<MixStrip> safe (this);
        std::vector<MenuItem> items;
        if (kind == Kind::Track)
        {
            items.push_back ({ "COPY STRIP", [safe, &proc, who]
            {
                if (safe == nullptr) return;
                proc.capturePluginStates();
                stripClip = proc.song.mixer.ch[safe->index]; haveStripClip = true;
                if (safe->page.onStatus) safe->page.onStatus (who + " COPIED (EQ, INSERTS, SENDS, FADER)");
            } });
            items.push_back ({ "PASTE STRIP", [safe, who]
            {
                if (safe == nullptr) return;
                if (! haveStripClip) { if (safe->page.onStatus) safe->page.onStatus ("NOTHING COPIED YET"); return; }
                const int i2 = safe->index;
                safe->page.edit ("PASTE " + who, false, [i2] (MixerSettings& m) { m.ch[i2] = stripClip; }, true);
            } });
            items.push_back ({ "RESET STRIP", [safe, who]
            {
                if (safe == nullptr) return;
                const int i2 = safe->index;
                safe->page.edit ("RESET " + who, false, [i2] (MixerSettings& m) { m.ch[i2] = ChannelStrip {}; }, true);
            } });
            items.push_back ({ "OPEN CHANNEL", [safe] { if (safe != nullptr) safe->page.openChannel (safe->index); } });
            // (item 12) the AUTO knobs: what each moves, and CLEAR - here, now that the channel page is the EQ only (POLAR); LEARN stays on
            // the effect pages
            for (int kn = 0; kn < 2; ++kn)
            {
                const auto& at = proc.song.mixer.trackAuto[index][kn];
                if (! at.valid()) continue;
                const juce::String nm = kn == 0 ? "AUTO A (V)" : "AUTO B (J)";
                items.push_back ({ "CLEAR " + nm + ": " + juce::String (at.name).toUpperCase(), [safe, kn, who]
                {
                    if (safe == nullptr) return;
                    const int i2 = safe->index;
                    safe->page.edit (who + (kn == 0 ? " AUTO A CLEARED" : " AUTO B CLEARED"), false, [i2, kn] (MixerSettings& m) { m.trackAuto[i2][kn] = AutoTarget {}; });
                } });
            }
        }
        else if (kind == Kind::Group)
        {
            const juce::String gw = whoName();
            items.push_back ({ "RENAME", [safe] { if (safe != nullptr) safe->renameGroup(); } });
            items.push_back ({ "RESET STRIP (KEEPS ITS NAME AND WHERE IT GOES)", [safe, gw]
            {
                if (safe == nullptr) return;
                const int g2 = safe->index;
                safe->page.edit ("RESET " + gw, false, [g2] (MixerSettings& m)
                {
                    GroupStrip fresh; fresh.name = m.group[g2].name; fresh.dest = m.group[g2].dest;
                    m.group[g2] = fresh;
                }, true);
            } });
        }
        else
        {
            items.push_back ({ "RESET STRIP", [safe, who]
            {
                if (safe == nullptr) return;
                const bool ret = safe->kind == Kind::Return;
                const int i2 = safe->index;
                safe->page.edit ("RESET " + who, false, [ret, i2] (MixerSettings& m)
                {
                    const MixerSettings fresh;
                    if (ret) m.ret[i2] = fresh.ret[i2]; else m.master = fresh.master;
                }, true);
            } });
        }
        showMenu (who, std::move (items));
    }
    // (CP16 review s7) a group's control (param 0 VOLUME, 1 / 2 SEND A / B, 3 BALANCE): AUTOMATE and its lane's EDIT / BYPASS / CLEAR - or,
    // for a send that couldn't move without making a loop, why not (it says so in the status line too)
    void addAutomationItems (std::vector<MenuItem>& items, int param, const juce::String& automateWords)
    {
        const int target = kModGroupStripBase + index;
        auto& proc = page.processor();
        std::string why;
        juce::Component::SafePointer<MixStrip> safe (this);
        if (mixroute::movingSendRefused (proc.song.mixer, proc.song.movedGroupSends(), target, param, &why))
        {
            const juce::String w (why);
            items.push_back ({ "CAN'T BE AUTOMATED OR MODULATED (WHY?)", [safe, w] { if (safe && safe->page.onStatus) safe->page.onStatus ("NOT AUTOMATED: " + w); } });
            return;
        }
        items.push_back ({ automateWords, [safe, target, param] { if (safe && safe->page.onAutomate) safe->page.onAutomate (target, param); } });
        if (page.automationItems) for (auto& m : page.automationItems (target, param)) items.push_back (std::move (m));
    }
    // (MOD-V4 B) MAP MODULATION on a strip's control (the mixer bank): its VOLUME, a send, PAN / BALANCE - where the strip has one a bank
    // moves (a track's: VOLUME, SEND A / B, PAN; a group's: VOLUME, SEND A / B, BALANCE; a return's: VOLUME, BALANCE; the master's: VOLUME).
    // A group's send that couldn't move without making a loop isn't offered (addAutomationItems says why)
    enum class BankCtl { Volume, SendA, SendB, Pan };
    std::pair<int, int> bankTarget (BankCtl c) const   // (tests too) {target, param}, or {-1, -1}
    {
        switch (kind)
        {
            case Kind::Track:  return { kModStripBase + index, c == BankCtl::Volume ? 0 : c == BankCtl::SendA ? 1 : c == BankCtl::SendB ? 2 : kModStripPan };
            case Kind::Group:  return { kModGroupStripBase + index, c == BankCtl::Volume ? 0 : c == BankCtl::SendA ? 1 : c == BankCtl::SendB ? 2 : 3 };
            case Kind::Return: return c == BankCtl::Volume ? std::pair<int, int> { kModReturnStripBase + index, 0 } : c == BankCtl::Pan ? std::pair<int, int> { kModReturnStripBase + index, 1 } : std::pair<int, int> { -1, -1 };
            case Kind::Master: return c == BankCtl::Volume ? std::pair<int, int> { kModMasterStrip, 0 } : std::pair<int, int> { -1, -1 };
        }
        return { -1, -1 };
    }
    std::vector<MenuItem> bankItemsFor (BankCtl c) { std::vector<MenuItem> v; addBankItems (v, c); return v; }   // (tests)
    // (MOD-V4 B) a track's VOLUME / SEND A / SEND B (param 0 / 1 / 2): AUTOMATE and its lane's EDIT / BYPASS / CLEAR, as a group's
    void addTrackAutomationItems (std::vector<MenuItem>& items, int param)
    {
        const int target = kModStripBase + index;
        juce::Component::SafePointer<MixStrip> safe (this);
        items.push_back ({ "AUTOMATE (DRAW ITS ENVELOPE)", [safe, target, param] { if (safe && safe->page.onAutomate) safe->page.onAutomate (target, param); } });
        if (page.automationItems) for (auto& m : page.automationItems (target, param)) items.push_back (std::move (m));
    }
    void addBankItems (std::vector<MenuItem>& items, BankCtl c)
    {
        const auto [target, param] = bankTarget (c);
        if (target < 0) return;
        auto& proc = page.processor();
        if (kind == Kind::Group && (c == BankCtl::SendA || c == BankCtl::SendB) && mixroute::movingSendRefused (proc.song.mixer, proc.song.movedGroupSends(), target, param, nullptr)) return;
        const juce::String what = c == BankCtl::Volume ? "VOLUME" : c == BankCtl::SendA ? "SEND A" : c == BankCtl::SendB ? "SEND B" : (kind == Kind::Track ? "PAN" : "BALANCE");
        juce::Component::SafePointer<MixStrip> safe (this);
        for (auto& m : bankMenuItems (proc, target, param, whoName() + ": " + what, [safe] (const juce::String& s) { if (safe) { if (safe->page.onStatus) safe->page.onStatus (s); safe->refresh(); } }))
            items.push_back (std::move (m));
    }
    // right-click on an insert slot: COPY / PASTE / CLEAR / BYPASS / OPEN
    void slotMenu (int slot) { page.slotMenu (slot); }   // (Production Workflow items 5 + 36: the shared FX-slot menu)

    bool pol() const { return modern::appliesTo (page) && modern::live().polar(); }
    juce::Colour inkOf() const { const auto& T = modern::live(); return kind == Kind::Track || kind == Kind::Group ? T.trackColour[index % 16] : kind == Kind::Return ? scheme::as (index == 0 ? scheme::SendA : scheme::SendB, index == 0 ? 0xff78d7b8 : 0xffe5a0c7) : scheme::as (scheme::Master, 0xffb391fa); }
    juce::String overLine() const { return kind == Kind::Track ? "TRK " + juce::String (index + 1).paddedLeft ('0', 2) : kind == Kind::Group ? "GROUP " + juce::String (index + 1) : kind == Kind::Return ? juce::String ("RETURN") : juce::String ("MASTER"); }
    void paintName (juce::Graphics& g)
    {
        namespace P = modern::polar; const auto& T = modern::live();
        auto r = nameBtn.getLocalBounds().toFloat();
        if (stuck) { g.setColour (P::col::of (0x202a34)); g.fillRect (r); }
        g.setColour (P::col::of (nameBtn.isOver() ? 0x172736 : 0x111c27)); g.fillRoundedRectangle (r, T.s (2));
        if (page.pickedStrip() == eqChannel()) { g.setColour (P::col::of (0x30c9eb)); g.drawRoundedRectangle (r.reduced (0.5f), T.s (2), 1.0f); }
        auto nm = kind == Kind::Track ? juce::String (page.processor().song.trackNames[(size_t) index]).toUpperCase() : kind == Kind::Group ? juce::String (page.processor().song.mixer.group[index].name).toUpperCase() : nameBtn.getButtonText().toUpperCase();
        const bool tall = r.getHeight() >= T.s (40);
        if (nm.isEmpty()) nm = tall ? (kind == Kind::Track ? "TRACK " : "GROUP ") + juce::String (index + 1) : overLine();
        const auto small = T.label (P::css (12)); auto f = T.label (std::min ({ P::css (19), r.getWidth() / T.scale * 0.30f, r.getHeight() / T.scale * 0.80f }));
        if (const float w = juce::GlyphArrangement::getStringWidth (f, nm); w > r.getWidth() - T.s (6)) f = f.withHorizontalScale (std::max (0.62f, (r.getWidth() - T.s (6)) / w));
        const auto ink = muteBtn.getToggleState() ? T.muted : inkOf();
        if (! tall) { g.setFont (f); g.setColour (ink); g.drawText (nm, r, juce::Justification::centred, true); return; }
        const float h1 = T.s (15), h2 = T.s (22), y = r.getCentreY() - (h1 + h2 + T.s (2)) * 0.5f;
        modern::paint::text (g, overLine(), r.withY (y).withHeight (h1), small, P::col::of (0x9caeba), juce::Justification::centred);
        g.setFont (f); g.setColour (ink); g.drawText (nm, r.withY (y + h1 + T.s (2)).withHeight (h2), juce::Justification::centred, true);
    }
    // (PW.8 A, docs/design/approved-polar-mixer-alignment-2026-12-26) the approved strip: every strip on show has the same rows at the same
    // places, whatever is in it (the page reckons them once, StripPlan). COMPACT: inserts 1-3 and one key for 4-8; FULL: all eight; FADERS: none
    // of them, nor the sends and routing. What a return or the master has no use for is a plain grey area of the same size
    void layoutPolar()
    {
        const auto& T = modern::live(); const auto& p = page.stripPlan();
        auto r = getLocalBounds().reduced (T.si (6), T.si (5)).withTrimmedTop (T.si (3));
        const int g = T.si (3), rh = p.row, wide = r.getWidth();
        const bool sends = kind == Kind::Track || kind == Kind::Group, dest = kind != Kind::Master;
        rowHeight = p.racks ? rh : 0;
        auto take = [&] (int h) { auto x = r.removeFromTop (h); r.removeFromTop (g); return x; };
        auto size = [&] (PixButton& b, float css) { b.getProperties().set ("prvTextH", modern::polar::css (std::min (css, (float) rh / T.scale * 0.64f))); };
        nameBtn.setBounds (take (p.head)); nameRow = nameBtn.getBounds();
        nameBtn.getProperties().set ("prvOwnFace", true); nameBtn.decorate = [this] (juce::Graphics& gg, juce::Rectangle<float>, const Theme::Palette&) { if (pol()) paintName (gg); };
        shownSlots = kChannelInserts; fitsAll = true; expanded = sendsAside = false;
        eqBtn.setVisible (p.racks); moreBtn.setVisible (p.racks && p.slots < kChannelInserts);
        for (int k = 0; k < kChannelInserts; ++k) slotBtn[k].setVisible (p.racks && k < p.slots);
        if (p.racks)
        {
            eqBtn.setBounds (take (rh)); size (eqBtn, 13);
            for (int k = 0; k < p.slots; ++k) { slotBtn[k].setBounds (take (rh)); size (slotBtn[k], 13); }
            if (p.slots < kChannelInserts) { moreBtn.setBounds (take (rh)); size (moreBtn, 13); }
        }
        spacerArea = {}; destArea = {};
        for (int s = 0; s < kSends; ++s) { send[s].setVisible (sends && p.racks); sendPt[s].setVisible (false); }
        pan.setVisible (dest && p.racks); for (auto& b : groupBtn) b.setVisible (dest && p.racks);
        if (p.racks)
        {
            const int routeTop = r.getY();
            auto panRow = [&] { pan.setBounds (take (rh)); };
            if (kind == Kind::Return) panRow();
            const int gapTop = r.getY();
            if (sends)
                for (int s = 0; s < kSends; ++s)
                {
                    auto l = take (rh); const bool two = wide >= T.si (92); sendPt[s].setVisible (two);
                    if (two) { sendPt[s].setBounds (l.removeFromRight (wide >= T.si (130) ? T.si (43) : T.si (35))); l.removeFromRight (T.si (2)); size (sendPt[s], 12); }
                    send[s].setBounds (l); send[s].textH = 0;
                }
            else for (int s = 0; s < kSends; ++s) take (rh);
            if (kind == Kind::Return) spacerArea = juce::Rectangle<int> (r.getX(), gapTop, wide, r.getY() - g - gapTop).toFloat();
            else if (dest) panRow(); else take (rh);
            const auto label = r.removeFromTop (T.si (13)); r.removeFromTop (T.si (2));
            if (dest) destArea = label.toFloat();
            const int w = (wide - T.si (2) * 3) / 4;
            for (int l = 0; l < 2; ++l)
            {
                auto gr = r.removeFromTop (p.groupKey); r.removeFromTop (T.si (2));
                for (int c = 0; c < 4 && dest; ++c)
                {
                    auto& b = groupBtn[l * 4 + c]; b.setBounds (c < 3 ? gr.removeFromLeft (w) : gr); if (c < 3) gr.removeFromLeft (T.si (2));
                    b.setButtonText ((w >= T.si (15) ? "G" : "") + juce::String (l * 4 + c + 1)); size (b, 12);
                }
            }
            if (! dest) spacerArea = juce::Rectangle<int> (r.getX(), routeTop, wide, r.getY() - T.si (2) - routeTop).toFloat();
        }
        auto low = [&] (int h) { auto x = r.removeFromBottom (h); r.removeFromBottom (g); return x; };
        auto ms = low (rh);
        muteBtn.setVisible (kind != Kind::Master); soloBtn.setVisible (sends);
        if (sends) { muteBtn.setBounds (ms.removeFromLeft ((ms.getWidth() - T.si (2)) / 2)); ms.removeFromLeft (T.si (2)); soloBtn.setBounds (ms); } else if (kind == Kind::Return) muteBtn.setBounds (ms);
        size (muteBtn, 13); size (soloBtn, 13);
        dbArea = low (p.db).toFloat();
        tagArea = r.removeFromBottom (p.tag).toFloat();   // (what moves the fader, in words: always there, so nothing shifts when something does)
        fader.setBounds (r);
        showOverflow();
        stick (page.stripScroll());
    }
    std::array<float, 5> moreShown { -1, 0, 0, 0, 0 };
    // COMPACT's one key for inserts 4-8: how many of them hold an effect, and whether any of those is automated or modulated
    void showOverflow()
    {
        if (! pol() || ! moreBtn.isVisible()) return;
        const auto& song = page.processor().song; int n = 0; bool a = false, m = false;
        for (int k = page.stripPlan().slots; k < kChannelInserts; ++k)
        {
            if (song.mixer.slot (slotIndex (k)).type == FxType::None) continue;
            ++n; const auto b = fxSlotBadge (song, slotIndex (k)); a = a || b.contains ("A"); m = m || b.contains ("M");
        }
        const auto& T = modern::live();
        const std::array<float, 5> now { (float) n, a ? 1.0f : 0.0f, m ? 1.0f : 0.0f, (float) moreBtn.getWidth(), T.s (100) };
        if (now == moreShown) return;   // (called on every meter tick: the words are measured only when something changed)
        moreShown = now;
        const float room = (float) moreBtn.getWidth() - T.s (a || m ? 48 : 8);
        juce::StringArray words; const auto range = juce::String (page.stripPlan().slots + 1) + juce::String::fromUTF8 ("\xe2\x80\x93") + juce::String (kChannelInserts), dot = juce::String::fromUTF8 (" \xc2\xb7 ");
        if (n > 0) words = { "SLOTS " + range + dot + juce::String (n) + " FX", range + dot + juce::String (n) + " FX", range + dot + juce::String (n), "+" + juce::String (n) };
        else words = { "+ " + juce::String (kChannelInserts - page.stripPlan().slots) + " EMPTY", "+ " + juce::String (kChannelInserts - page.stripPlan().slots) };
        auto t = words[words.size() - 1]; for (const auto& w : words) if (modern::polar::wordsW (T, w, 13) <= room) { t = w; break; }
        auto marks = juce::String (a ? "A" : "") + (m ? "M" : "");
        if (marks.isNotEmpty() && modern::polar::wordsW (T, words[1], 13) > room) { t = "+" + juce::String (n) + " " + marks; marks = {}; }   // (a narrow strip: the marks in the words, not over them)
        moreBtn.setButtonText (t); moreBtn.setToggleState (n > 0, juce::dontSendNotification);
        setSlotBadge (moreBtn, marks);
    }
    // (a window too short for the design: the strips scroll together, and each keeps its name in sight)
    void stick (int scroll)
    {
        const int lip = nameRow.getY() - modern::live().si (3);
        stuck = scroll > lip; nameBtn.setTopLeftPosition (nameRow.getX(), stuck ? nameRow.getY() + scroll - lip : nameRow.getY());
        if (stuck) nameBtn.toFront (false);
        nameBtn.repaint();
    }
    juce::Rectangle<int> nameRow; bool stuck = false;
    juce::Rectangle<float> destArea, tagArea, spacerArea;
    PixButton sendPt[kSends] { PixButton ("POST"), PixButton ("POST") };
    juce::String destWords() const
    {
        const auto& m = page.processor().song.mixer; const int d = kind == Kind::Track ? m.trackDest[index] : kind == Kind::Group ? m.group[index].dest : kind == Kind::Return ? m.ret[index].dest : 0;
        return (kind == Kind::Return ? "RETURN TO " : "TO ") + (d > 0 ? juce::String (m.group[d - 1].name.empty() ? "GROUP " + std::to_string (d) : m.group[d - 1].name).toUpperCase() : juce::String ("MASTER"));
    }

    void resized() override
    {
        if (pol()) { layoutPolar(); return; }
        nameBtn.getProperties().remove ("prvOwnFace"); nameBtn.decorate = nullptr; eqBtn.setVisible (true);
        for (auto& b : sendPt) b.setVisible (false);
        const float px = Theme::px;
        const int gap = std::max (1, (int) std::lround (px * 0.75f));
        auto r = getLocalBounds().reduced ((int) px * 1, (int) px * 1);
        r.removeFromTop ((int) (px * 3));
        // (CP16 review s3 / s4, owner-approved concept cp16_fader_layout) compact rows of fixed unit heights - a larger window makes the FADER
        // and its meter longer, never the rows: the name and EQ 7.5 units, each insert, send and PAN 6.5, the G1-G8 rows 6, the read-out 6.5,
        // M / S 7, the fader at least 45. FULL: all 8 inserts; where even that doesn't fit, the rows shrink to 85 % and then the inserts fold
        // to as many as fit with "+n". FADERS: no insert rack - its room goes to the fader. Every strip has the same height, so every strip
        // gets the same rows: the faders and the rows stay level across the mixer
        const bool faders = page.fadersMode();
        // (the pixel skins' text is 7 cells tall whatever the row, so their rows keep room for it: 8.5 - 9 units)
        const bool pixelText = ! modern::appliesTo (*this);
        const float uTop = pixelText ? 9.0f : 7.5f, uIns = pixelText ? 8.5f : 6.5f, uCtl = pixelText ? 8.5f : 6.5f, uG = pixelText ? 8.5f : 6.0f,
                    uDb = pixelText ? 8.5f : 6.5f, uMs = pixelText ? 9.0f : 7.0f, uFaderMin = 45.0f;
        auto unitsFor = [&] (int ins, bool more) { return 2 * uTop + (float) (ins + (more ? 1 : 0)) * uIns + (float) (kSends + 1) * uCtl + 2 * uG + uDb + uMs; };
        auto gapsFor = [&] (int ins, bool more) { return (2 + ins + (more ? 1 : 0) + kSends + 1 + 2 + 2) * gap + 2 * gap; };
        const int avail = r.getHeight() - (int) std::lround (px * uFaderMin);
        const int insWanted = faders ? 0 : kChannelInserts;
        float k = 1.0f;
        if ((int) std::ceil (unitsFor (insWanted, false) * px) + gapsFor (insWanted, false) > avail)
            k = juce::jlimit (0.85f, 1.0f, (float) (avail - gapsFor (insWanted, false)) / std::max (1.0f, unitsFor (insWanted, false) * px));
        auto H = [&] (float u) { return std::max (1, (int) std::lround (u * k * px)); };
        const int topH = H (uTop), insH = H (uIns), ctlH = H (uCtl), gRowH = H (uG), dbH = H (uDb), msH = H (uMs);
        auto rowsPx = [&] (int ins, bool more) { return 2 * topH + (ins + (more ? 1 : 0)) * insH + (kSends + 1) * ctlH + 2 * gRowH + dbH + msH + gapsFor (ins, more); };
        fitsAll = faders || rowsPx (kChannelInserts, false) <= avail;
        rowHeight = faders ? 0 : insH;
        spare.clear();
        auto take = [&] (int h) { auto x = r.removeFromTop (h); r.removeFromTop (gap); return x; };
        auto gRow = [&] { return take (gRowH); };
        auto row = [&] { return take (ctlH); };
        // the keys' text: as large as its row holds (the usual 22 where it fits; never below 11)
        auto textFit = [&] (juce::Component& b, float widthLimited)
        {
            float th = 0.0f;
            if (modern::appliesTo (*this))
            {
                const auto& T = modern::live();
                const float lim = ((float) b.getHeight() - T.s (4)) / T.scale;
                if (lim < 22.0f) th = std::max (11.0f, lim);
            }
            if (widthLimited > 0) th = th > 0 ? std::min (th, widthLimited) : widthLimited;
            if (th > 0) b.getProperties().set ("prvTextH", th); else b.getProperties().remove ("prvTextH");
        };
        // (CP16 review s4) the sends' and PAN's words the same size as the keys' beside them (they were 60 % of the row)
        auto barFit = [&] (MiniBar& b)
        {
            b.textH = 0.0f;
            if (! modern::appliesTo (*this)) return;
            const auto& T = modern::live();
            b.textH = juce::jlimit (9.0f, 20.0f, ((float) b.getHeight() - T.s (4)) / T.scale);
        };

        nameBtn.setBounds (take (topH));
        // (Mac feedback MF-002) a narrow strip (POLAR's ALL 16): its name a size smaller rather than cut ("SEND A", "MASTER")
        {
            float widthLimited = 0.0f;
            if (modern::appliesTo (*this))
            {
                const auto& T = modern::live();
                const float room = (float) nameBtn.getWidth() - T.s (8);
                const float w = juce::GlyphArrangement::getStringWidth (T.label (22.0f), T.caps (nameBtn.getButtonText()));
                if (w > room && w > 0) widthLimited = std::max (11.0f, 22.0f * room / w);
            }
            textFit (nameBtn, widthLimited);
        }
        eqBtn.setBounds (take (topH));   // (CP15 review s3 / s8: a group's, a return's and the master's EQ - the same key as a track's)
        textFit (eqBtn, 0);
        r.removeFromTop (gap);
        {
            // the insert rack (FULL): all 8, or as many as fit and "+n" - which opens all 8 on every strip until LESS (the sends and pan step
            // aside while they're open if the fader would otherwise vanish). FADERS: none shown - the inserts still play, untouched
            int fit = kChannelInserts;
            if (! fitsAll) { fit = 0; while (fit < kChannelInserts && rowsPx (fit + 1, true) <= avail) ++fit; }
            expanded = ! faders && ! fitsAll && page.insertsOpen();
            shownSlots = faders ? 0 : fitsAll ? kChannelInserts : std::max (kLegacyInserts, fit);
            const int showing = expanded ? kChannelInserts : shownSlots;
            const int lowerH = (kSends + 1) * (ctlH + gap) + 2 * (gRowH + gap) + dbH + msH + 2 * gap;
            const bool aside = expanded && r.getHeight() - (kChannelInserts + 1) * (insH + gap) < (int) (px * 15) + lowerH;
            for (int k2 = 0; k2 < kChannelInserts; ++k2)
            {
                slotBtn[k2].setVisible (k2 < showing);
                if (k2 < showing) slotBtn[k2].setBounds (take (insH));
                textFit (slotBtn[k2], 0);
            }
            moreBtn.setVisible (! faders && ! fitsAll);
            if (! faders && ! fitsAll) moreBtn.setBounds (take (insH));
            textFit (moreBtn, 0);
            sendsAside = aside;
        }
        r.removeFromTop (gap);
        for (int s = 0; s < kSends; ++s)
        {
            send[s].setVisible ((kind == Kind::Track || kind == Kind::Group) && ! sendsAside);
            if (sendsAside) continue;
            auto sr = row();
            if (kind == Kind::Track || kind == Kind::Group) { send[s].setBounds (sr); barFit (send[s]); }
        }
        pan.setVisible (kind != Kind::Master && ! sendsAside);
        if (! sendsAside)
        {
            auto panRow = row();
            if (kind != Kind::Master) { pan.setBounds (panRow); barFit (pan); }
        }
        // (item 13) G1-G4 / G5-G8 under PAN: four to a row across the strip; "G1" where it reads, else the number alone
        const bool gKeys = kind != Kind::Master;   // (CP15 review s5: a return's destination too)
        for (auto& b : groupBtn) b.setVisible (gKeys && ! sendsAside);
        if (! gKeys && ! sendsAside) { gRow(); gRow(); }   // (the master: the same two rows, so every fader starts level)
        if (gKeys && ! sendsAside)
        {
            const int gGap = std::max (1, gap / 2);
            for (int rowN = 0; rowN < 2; ++rowN)
            {
                auto gr = gRow();
                const int w = (gr.getWidth() - 3 * gGap) / 4;
                for (int c = 0; c < 4; ++c)
                {
                    auto& b = groupBtn[rowN * 4 + c];
                    b.setBounds (c < 3 ? gr.removeFromLeft (w) : gr);
                    if (c < 3) gr.removeFromLeft (gGap);
                    const juce::String full = "G" + juce::String (rowN * 4 + c + 1), shortT = juce::String (rowN * 4 + c + 1);
                    const juce::String want = (float) b.getWidth() >= px * 9.0f ? full : shortT;
                    if (b.getButtonText() != want) b.setButtonText (want);
                    textFit (b, 0);
                }
            }
        }

        auto bottomRow = [&] (int h) { auto x = r.removeFromBottom (h); r.removeFromBottom (gap); return x; };
        auto ms = bottomRow (msH);
        if (kind == Kind::Track || kind == Kind::Group)
        {
            const int w = (ms.getWidth() - gap) / 2;
            muteBtn.setBounds (ms.removeFromLeft (w));
            ms.removeFromLeft (gap);
            soloBtn.setBounds (ms);
        }
        else if (kind == Kind::Return) muteBtn.setBounds (ms);
        textFit (muteBtn, 0); textFit (soloBtn, 0);
        dbArea = bottomRow (dbH).toFloat();
        fader.setBounds (r);
    }

    MixerPage& page;
    const Kind kind;
    const int index;
    PixButton nameBtn { "" }, eqBtn { "EQ" };
    std::unique_ptr<juce::TextEditor> nameEdit;   // (item 11)
    PixButton slotBtn[kChannelInserts] { PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---"), PixButton ("---") };
    PixButton moreBtn { "+5" };      // (mixer stage 6)
    juce::String tagShown;
    int  inOver = 0;                 // (item 39: frames left showing an input overload)
    bool expanded = false, fitsAll = true, sendsAside = false;
    int rowHeight = 0;   // (CP15 review s2) this layout's row height, px (tests)
    int  shownSlots = kChannelInserts;
    MiniBar send[kSends] { MiniBar ("A"), MiniBar ("B") };
    bool sendBlocked[kSends] {};   // (CP18 review s2: a drag from zero rule 1 refused - the send stays at zero, no undo step)
    MiniBar pan { "PAN" };
    PixButton groupBtn[kGroups] { PixButton ("G1", true), PixButton ("G2", true), PixButton ("G3", true), PixButton ("G4", true),
                                  PixButton ("G5", true), PixButton ("G6", true), PixButton ("G7", true), PixButton ("G8", true) };   // (item 13)
    FaderMeter fader;
    PixButton muteBtn { "M", true }, soloBtn { "S", true };
    juce::Rectangle<float> dbArea;
    std::vector<std::pair<juce::Rectangle<float>, juce::String>> spare;
};

// the strips' window on the page (POLAR): their height, how far down it is looking, and its bar when they are taller than it
struct MixerPage::StripDeck : juce::Component, juce::ScrollBar::Listener
{
    explicit StripDeck (MixerPage& p) : page (p) { bar.setAutoHide (false); bar.addListener (this); addChildComponent (bar); setInterceptsMouseClicks (false, true); setWantsKeyboardFocus (false); }
    void show (juce::Rectangle<int> area, int height, bool clips)
    {
        const bool under = page.dockBelow; const int was = content;
        setPaintingIsUnclipped (! clips); setInterceptsMouseClicks (clips, true);
        content = height; barW = clips && height > area.getHeight() ? modern::live().si (12) : 0;
        setBounds (area); bar.setVisible (barW > 0);
        const int most = std::max (0, content - area.getHeight());
        // (MODULATION opened under a short mixer: the sends, PAN and faders - what it moves - are what comes into view; closed: the top again)
        if (under != wasUnder || was == 0) at = under ? most : 0;
        wasUnder = under; at = juce::jlimit (0, most, at);
        if (barW > 0)
        {
            bar.setBounds (getWidth() - barW + modern::live().si (3), 0, barW - modern::live().si (3), getHeight()); bar.toFront (false);
            bar.setRangeLimits (0.0, (double) content, juce::dontSendNotification); bar.setCurrentRange ((double) at, (double) getHeight(), juce::dontSendNotification); bar.setSingleStepSize (modern::live().s (24));
        }
    }
    int scroll() const { return at; }
    int stripsWidth() const { return getWidth() - barW; }
    void scrollTo (int y)
    {
        y = juce::jlimit (0, std::max (0, content - getHeight()), y); if (y == at) return;
        at = y; bar.setCurrentRange ((double) at, (double) getHeight(), juce::dontSendNotification);
        for (auto& s : page.strips) if (s->isVisible()) { s->setTopLeftPosition (s->getX(), -at); s->stick (at); }
    }
    void scrollBarMoved (juce::ScrollBar*, double start) override { scrollTo (juce::roundToInt (start)); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    { if (barW > 0) scrollTo (at - juce::roundToInt (w.deltaY * 256.0f)); else juce::Component::mouseWheelMove (e, w); }
    MixerPage& page; juce::ScrollBar bar { true };
    int content = 0, at = 0, barW = 0; bool wasUnder = false;
};

// ---------------------------------------------------------------------------
MixerPage::MixerPage (PaulaProcessor& p) : proc (p), eqGraph (p)
{
    Theme::markDarkPage (*this);   // (dark with light text in the dark skin)
    getProperties().set ("prvModern", true);   // (Beta 2: the mixer in the MUTATOR / POLAR design system; the retro skins as before)
    setWantsKeyboardFocus (true);
    setOpaque (true);

    closeBtn.onClick = [this] { if (onClose) onClose(); };
    backBtn.onClick = [this]
    {
        // an instrument's own insert: back to that instrument's page
        // (or, from its EQ / FX page, back to that)
        if (currentPage == Page::Effect && isInstrumentSlot (fxSlot) && effectReturn == Page::Channel && chInstrument >= 0) { openInstrument (chInstrument); return; }
        if (currentPage == Page::Effect && isInstrumentSlot (fxSlot) && onBackFromInstrument) { onBackFromInstrument(); return; }
        if (currentPage == Page::Channel && chInstrument >= 0 && onBackFromInstrument) { onBackFromInstrument(); return; }
        if (currentPage == Page::Effect && effectReturn == Page::Channel) openChannel (chTrack);
        else showStrips();
    };
    modPage = std::make_unique<ModPage> (proc, *this);
    modPage->onStatus = [this] (const juce::String& t) { if (onStatus) onStatus (t); };
    // (Test Build 6, WP8) the device modulation section and the GATE's step editor (POLAR's FX device)
    devMods = std::make_unique<DeviceModPanel> (proc, *this);
    devMods->onStatus = [this] (const juce::String& t) { if (onStatus) onStatus (t); };
    devMods->onOpenModPage = [this] (int m) { showMods (m); };
    devMods->onExpand = [this] { setFxModsExpanded (true); };   // (item 1, option B)
    fxBackBtn.onClick = [this] { setFxModsExpanded (false); };
    addChildComponent (fxBackBtn);
    addChildComponent (*devMods);
    addChildComponent (*modPage);
    // (PW.6, as approved) POLAR: MODULATION opens the channels' banks under the strips, and closes them again; the song's older modulators are
    // the matrix's SONG MODULATORS. Other skins: the MODULATION page as before
    modsBtn.onClick = [this] { if (onModulation && integratedPages && modV4Default()) onModulation (! dockBelow); else showMods(); };
    addChildComponent (modsBtn);
    // (owner testing corrections, POLAR) GROUPS: the groups' strips in the mixer (again: back to the tracks); another skin: the GROUPS page
    groupsBtn.onClick = [this] { if (polarStripTabs()) showGroupsView (! groupsViewShown()); else if (onOpenGroups) onOpenGroups(); };
    addChildComponent (groupsBtn);
    duckBtn.setClickingTogglesState (false);
    duckBtn.onClick = [this] { setDuckPanel (! duckOn); };
    addChildComponent (duckBtn);
    for (int t = 0; t < kMixTracks; ++t)
    {
        duckFromBtn[t] = std::make_unique<PixButton> (juce::String (t + 1), true);
        duckToBtn[t] = std::make_unique<PixButton> (juce::String (t + 1), true);
        duckFromBtn[t]->setClickingTogglesState (false);
        duckToBtn[t]->setClickingTogglesState (false);
        duckFromBtn[t]->onClick = [this, t] { toggleDuckTrack (true, t); };
        duckToBtn[t]->onClick = [this, t] { toggleDuckTrack (false, t); };
        addChildComponent (*duckFromBtn[t]);
        addChildComponent (*duckToBtn[t]);
    }
    duckDepth.format = [] (float v) { return v >= 0.995f ? juce::String ("SILENT") : juce::String (20.0 * std::log10 (1.0 - v), 1) + " DB"; };
    duckDepth.defaultValue = 0.6f;
    duckDepth.onDragStart = [this] { proc.history.mixer ("DUCK DEPTH", true); };
    duckDepth.onChange = [this] (float v) { proc.withLock ([&] { proc.song.mixer.duck.depth = v; }); };
    duckRelease.format = [] (float v) { return juce::String (juce::roundToInt (duckReleaseMs (v))) + " MS"; };
    duckRelease.defaultValue = duckReleaseSlider (150.0f);
    duckRelease.onDragStart = [this] { proc.history.mixer ("DUCK RELEASE", true); };
    duckRelease.onChange = [this] (float v) { proc.withLock ([&] { proc.song.mixer.duck.releaseMs = duckReleaseMs (v); }); };
    duckOthersBtn.onClick = [this] { duckAllOthers(); };
    duckClearBtn.onClick = [this] { clearDuck(); };
    for (auto* c : std::initializer_list<juce::Component*> { &duckDepth, &duckRelease, &duckOthersBtn, &duckClearBtn }) addChildComponent (c);
    // (CP18 review s2 / s3) G1-G8 in the DUCKED row - "duck the bass group from the kick" is one key - and LINE UP for the tracks' dip
    for (int g = 0; g < kGroups; ++g)
    {
        duckGroupBtn[g] = std::make_unique<PixButton> ("G" + juce::String (g + 1), true);
        duckGroupBtn[g]->setClickingTogglesState (false);
        duckGroupBtn[g]->onClick = [this, g] { toggleDuckGroup (g); };
        addChildComponent (*duckGroupBtn[g]);
    }
    duckLineUpBtn.setClickingTogglesState (false);
    duckLineUpBtn.onClick = [this] { setDuckLineUp (! proc.song.mixer.duck.aligned); };
    setTip (&duckLineUpBtn, "LINE UP\nThe ducked TRACKS dip together with the trigger as you hear it, even through latent effects and plug-ins.\n"
                            "Off: as this song was saved by an earlier version (the dip a little early when effects add delay). New songs line up; groups always do");
    addChildComponent (duckLineUpBtn);
    lowEndBtn.setClickingTogglesState (false);
    lowEndBtn.onClick = [this] { setLowEnd (! lowEndOn); };
    addChildComponent (lowEndBtn);
    meterBtn.setClickingTogglesState (false);
    meterBtn.onClick = [this] { setMeterPoint ((meterPt + 1) % 3); };
    meterBtn.onRightClick = [this]
    {
        juce::Component::SafePointer<MixerPage> safe (this);
        showMenu ("THE STRIPS' METERS MEASURE", { { "POST FADER - WHAT IS HEARD (THE USUAL)", [safe] { if (safe) safe->setMeterPoint (0); } },
                                                 { "PRE FADER (DIAGNOSTIC)", [safe] { if (safe) safe->setMeterPoint (1); } },
                                                 { "INPUT - BEFORE EQ AND INSERTS (DIAGNOSTIC)", [safe] { if (safe) safe->setMeterPoint (2); } } });
    };
    setTip (&meterBtn, "METER POINT\nClick: POST FADER (what is heard) > PRE FADER > INPUT (before the EQ and inserts) - right-click to pick.\n"
                       "Each meter shows its point when that sound is heard. The master always shows the output");
    addChildComponent (meterBtn);
    // (CP16 review s4) FULL / FADERS - remembered on this computer (not in songs); FULL the first time
    stripFaders = prefs().getBoolValue ("mixerFadersView", false);
    stripCompact = prefs().getBoolValue ("mixerCompactView", approvedDefaults());
    stripWidth = prefs().getIntValue ("mixerWidth", approvedDefaults() ? -1 : 1);
    for (int w = 0; w < 3; ++w) { widthKey[w].setClickingTogglesState (false); widthKey[w].onClick = [this, w] { setStripWidth (w); }; addChildComponent (widthKey[w]); }
    bankPrev.onClick = [this] { stepStripBank (-1); }; bankNext.onClick = [this] { stepStripBank (1); };
    compactBtn.setClickingTogglesState (false); compactBtn.onClick = [this] { setCompact (true); };
    setTip (&compactBtn, "COMPACT\nEvery strip with its inserts 1-3 and one key for 4-8 (how many hold an effect; click it for all eight)");
    pickEq.onClick = [this] { openChannel (stripPicked); };
    pickFx.onClick = [this]
    {
        // the picked channel's first effect, or its first place for one
        const int c = stripPicked;
        auto slot = [c] (int k) { return c < kEqChannelGroup0 ? trackSlot (c, k) : c < kEqChannelReturn0 ? groupSlot (c - kEqChannelGroup0, k) : c < kEqChannelMaster ? returnSlot (c - kEqChannelReturn0, k) : masterSlot (k); };
        int at = 0; for (int k = kChannelInserts; --k >= 0;) if (proc.song.mixer.slot (slot (k)).type != FxType::None) at = k;
        openEffect (slot (at));
    };
    pickMod.onClick = [this] { if (dockFollowHook()) dockFollowHook() (bankFor (kModEqBase + stripPicked)); if (onModulation) onModulation (! dockBelow); };
    for (auto* b : { &bankPrev, &bankNext, &compactBtn, &pickEq, &pickFx, &pickMod }) addChildComponent (*b);
    for (auto* b : { &fullBtn, &fadersBtn }) { b->setClickingTogglesState (false); addChildComponent (*b); }
    fullBtn.onClick = [this] { if (polar()) setCompact (false); setFadersMode (false); };
    fadersBtn.onClick = [this] { setFadersMode (true); };
    fullBtn.setToggleState (! stripFaders, juce::dontSendNotification);
    fadersBtn.setToggleState (stripFaders, juce::dontSendNotification);
    setTip (&fullBtn, "FULL\nEvery strip with its insert rack - names, EQ, 8 inserts, sends, PAN, G1-G8, fader, meter, M / S");
    setTip (&fadersBtn, "FADERS\nThe insert rack hidden and its room given to the faders and meters (the effects still play; nothing else changes)");
    modulateBtn.onClick = [this] { modulate(); };
    addChildComponent (modulateBtn);
    for (int k = 0; k < kInstMacros; ++k)
    {
        macroBar[k] = std::make_unique<MiniBar> ("MACRO " + juce::String (k + 1));
        macroBar[k]->onDragStart = [this, k] { proc.history.mixer ("INSTRUMENT MACRO " + juce::String (k + 1), true); };
        macroBar[k]->onChange = [this, k] (float v) { if (chInstrument >= 0) proc.withLock ([&] { proc.song.mixer.instMacro[chInstrument][k].value = v; }); };
        macroBtn[k] = std::make_unique<PixButton> ("TARGETS...");
        macroBtn[k]->onClick = [this, k] { showMacroMenu (k); };
        addChildComponent (*macroBar[k]);
        addChildComponent (*macroBtn[k]);
    }
    resetAllBtn.onClick = [this]
    {
        edit ("RESET MIXER", false, [] (MixerSettings& m) { m = MixerSettings {}; }, true);
        if (onStatus) onStatus ("MIXER RESET - FLAT AGAIN (UNDO TO GET IT BACK)");
    };
    prevBtn.onClick = [this]
    {
        if (currentPage == Page::Channel) openChannel (stepEqChannel (-1));
        else if (currentPage == Page::Effect)
        {
            // (an instrument's inserts go round its own four; the mixer's go round the mixer)
            if (isInstrumentSlot (fxSlot)) openEffect (instrumentSlot (instrumentOfSlot (fxSlot), (insertOfSlot (fxSlot) + kInstInserts - 1) % kInstInserts));
            else openEffect (stepMixerSlot (fxSlot, -1));
        }
    };
    nextBtn.onClick = [this]
    {
        if (currentPage == Page::Channel) openChannel (stepEqChannel (1));
        else if (currentPage == Page::Effect)
        {
            if (isInstrumentSlot (fxSlot)) openEffect (instrumentSlot (instrumentOfSlot (fxSlot), (insertOfSlot (fxSlot) + 1) % kInstInserts));
            else openEffect (stepMixerSlot (fxSlot, +1));
        }
    };
    for (auto* c : std::initializer_list<juce::Component*> { &closeBtn, &backBtn, &resetAllBtn, &prevBtn, &nextBtn })
        addChildComponent (c);

    // ---- strips
    for (int t = 0; t < kMixTracks; ++t) strips.push_back (std::make_unique<MixStrip> (*this, MixStrip::Kind::Track, t));
    stripPageBtn.onClick = [this] { stripPage = stripPage == 0 ? 1 : 0; updateVisibility(); };
    addChildComponent (stripPageBtn);
    for (int v = 0; v < 3; ++v)
    {
        stripTab[v].getProperties().set ("prvTab", true);   // (POLAR's tabs: mutually exclusive, the one shown lit)
        stripTab[v].onClick = [this, v] { setStripView (v); };
        addChildComponent (stripTab[v]);
    }
    for (int r = 0; r < kReturns; ++r)   strips.push_back (std::make_unique<MixStrip> (*this, MixStrip::Kind::Return, r));
    strips.push_back (std::make_unique<MixStrip> (*this, MixStrip::Kind::Master, 0));
    // (owner testing corrections 22 Dec 2026, priority 2) the 8 groups' strips - shown on the GROUPS view (POLAR), with the returns and the master
    for (int g = 0; g < kGroups; ++g) strips.push_back (std::make_unique<MixStrip> (*this, MixStrip::Kind::Group, g));
    // (PW.8 A) the strips on a deck of their own: in POLAR it is their window on the page, and scrolls them together where a window is too
    // short for the design's rows; in another skin it is the whole page and never in the way
    deck = std::make_unique<StripDeck> (*this);
    addAndMakeVisible (*deck);
    for (auto& s : strips) deck->addChildComponent (*s);

    // ---- channel page
    // the EQ: the graph's points, and the selected point's controls under it
    eqGraph.onChanged = [this] { refreshPoint(); };
    eqGraph.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    addChildComponent (eqGraph);
    ptGain.bipolar = true;
    ptFreq.defaultValue = mixmap::freqToSlider (1000.0f);
    ptGain.defaultValue = mixmap::gainToSlider (0.0f);
    ptQ.defaultValue = mixmap::qToSlider (1.0f);
    ptFreq.format = [] (float v) { return hzText (mixmap::sliderToFreq (v)); };
    ptGain.format = [] (float v) { return dbSigned (mixmap::sliderToGain (v)); };
    ptQ.format = [] (float v) { return juce::String (mixmap::sliderToQ (v), 2); };
    auto band = [this]() -> EqBand* { const int b = eqGraph.selected; return b >= 0 && b < kEqBands && curEq().band[b].used ? &curEq().band[b] : nullptr; };
    for (int c = 0; c < 3; ++c)
    {
        // (PW.7, POLAR) the picked point on dials: the bars' own settings, moved by the same bank as the graph's right-click
        auto& d = eqDial[c]; auto* bar = c == 0 ? &ptFreq : c == 1 ? &ptGain : &ptQ;
        d.rotary = d.knob = d.nameBelow = true;
        d.format = bar->format; d.defaultValue = bar->defaultValue;
        d.onChange = [bar] (float v) { if (bar->onChange) bar->onChange (v); };
        auto param = [this, c] { return eqGraph.selected * kModEqPointParams + c; };
        auto name = [this, c] { static const char* w[] = { "FREQ", "GAIN", "Q" }; const auto who = chInstrument >= 0 ? "INSTRUMENT " + juce::String::toHexString (chInstrument + 1).paddedLeft ('0', 2).toUpperCase() + " EQ" : juce::String (proc.song.mixer.eqChannelName (chTrack)) + " EQ";
                                 return who + ": POINT " + juce::String (eqGraph.selected + 1) + " " + w[c];   /* as the graph's own menu names it */ };
        auto here = [this] { return eqDockTarget() >= 0 && eqGraph.selected >= 0; };
        d.onRightClick = [this, param, name, here] { if (! here()) return; juce::Component::SafePointer<MixerPage> safe (this); showMenu (name(), bankMenuItems (proc, eqDockTarget(), param(), name(), [safe] (const juce::String& m) { if (safe && safe->onStatus) safe->onStatus (m); })); };
        d.onRingDrag = [this, param, name, here] (float total, bool first) { return here() ? ringDragBank (proc, eqDockTarget(), param(), name(), total, first) : juce::String(); };
        setModTarget (d, [this, param, name, here] (juce::Point<float>) { return here() ? ModTargetRef { eqDockTarget(), param(), name(), {} } : ModTargetRef {}; });
        addChildComponent (d);
    }
    ptFreq.onChange = [this, band] (float v) { if (auto* e = band()) { eqGraph.movePoint (eqGraph.selected, mixmap::sliderToFreq (v), e->gain, true); } };
    ptGain.onChange = [this, band] (float v) { if (auto* e = band()) { eqGraph.movePoint (eqGraph.selected, e->freq, mixmap::sliderToGain (v), true); } };
    ptQ.onChange    = [this, band] (float v) { if (band() != nullptr) { eqGraph.setQ (eqGraph.selected, mixmap::sliderToQ (v), true); } };
    ptOn.onClick = [this, band] { if (band() != nullptr) eqGraph.setOn (eqGraph.selected, ptOn.getToggleState()); else refreshPoint(); };
    ptRemove.onClick = [this] { eqGraph.removePoint (eqGraph.selected); };
    ptType.onClick = [this, band]
    {
        if (band() == nullptr) return;
        juce::Component::SafePointer<MixerPage> safe (this);
        std::vector<MenuItem> items;
        for (int t = 0; t < (int) EqType::Count; ++t)
            items.push_back ({ juce::String (eqTypeName ((EqType) t)), [safe, t] { if (safe) safe->eqGraph.setType (safe->eqGraph.selected, (EqType) t); } });
        showMenu ("EQ POINT " + juce::String (eqGraph.selected + 1), items);
    };
    eqSpecBtn.setToggleState (eqGraph.showSpectrum, juce::dontSendNotification);
    eqSpecBtn.onRightClick = [this] { eqGraph.showColourMenu(); };   // (its colour: one of 8)
    eqSpecBtn.onClick = [this]
    {
        eqGraph.showSpectrum = eqSpecBtn.getToggleState();
        prefs().setValue ("eqSpectrum", eqGraph.showSpectrum); prefs().saveIfNeeded();
        eqGraph.repaint();
    };
    for (auto* c : std::initializer_list<juce::Component*> { &ptType, &ptOn, &ptRemove, &eqSpecBtn, &ptFreq, &ptGain, &ptQ })
        addChildComponent (c);
    eqFlatBtn.onClick = [this]
    {
        if (chInstrument >= 0)
        {
            proc.history.instrument (chInstrument, "EQ FLAT");
            proc.withLock ([&] { proc.song.instruments[(size_t) chInstrument].eq = ChannelEq {}; });
        }
        else edit (juce::String (proc.song.mixer.eqChannelName (chTrack)).toUpperCase() + " EQ FLAT", false, [this] (MixerSettings& m) { m.eqOfChannel (chTrack) = ChannelEq {}; });
        eqGraph.selectFirst();
        refreshPoint();
    };
    addChildComponent (eqFlatBtn);
    // (item 40, CP15 review s8) BYPASS: heard flat, every point kept; A | B: which set is heard (the other waits); A / B: copy one to the
    // other, or RESET both; PRESETS: save the set heard under a name (for any EQ page, any song), load one into it, delete one
    eqBypassBtn.onClick = [this] { const bool on = eqBypassBtn.getToggleState(); editCurEq (on ? "EQ BYPASS ON" : "EQ BYPASS OFF", [on] (ChannelEq& q) { q.bypass = on; }); };
    eqABtn.onClick = [this] { editCurEq ("EQ A", [] (ChannelEq& q) { q.selectAB (false); }); };
    eqBBtn.onClick = [this] { editCurEq ("EQ B", [] (ChannelEq& q) { q.selectAB (true); }); };
    eqABMenuBtn.onClick = [this] { showMenu (eqOwnerName() + " EQ A / B", eqABMenuItems()); };
    eqPresetBtn.onClick = [this] { showMenu (eqOwnerName() + " EQ PRESETS", eqPresetMenuItems()); };
    setTip (&eqBypassBtn, "EQ BYPASS\nLit: this EQ is heard flat - its points are kept, and come back when you switch it off");
    setTip (&eqABtn, "EQ A\nHear set A (lit: heard). Each EQ keeps two sets of points; COPY in A / B copies one to the other");
    setTip (&eqBBtn, "EQ B\nHear set B (lit: heard)");
    setTip (&eqABMenuBtn, "EQ A / B\nCOPY A TO B, COPY B TO A, RESET A AND B");
    setTip (&eqPresetBtn, "EQ PRESETS\nSave the points heard under a name - for any EQ page in any song - and load one into this EQ");
    for (auto* b : { &eqBypassBtn, &eqABtn, &eqBBtn, &eqABMenuBtn, &eqPresetBtn }) addChildComponent (*b);
    for (int k = 0; k < kChannelInserts; ++k)
    {
        chInsert[k].onClick = [this, k]
        {
            const int s = chInstrument >= 0 ? instrumentSlot (chInstrument, k) : trackSlot (std::min (chTrack, kMixTracks - 1), k);
            clickInsert (s, juce::ModifierKeys::currentModifiers.isShiftDown());   // (PW6-C03)
            if (currentPage == Page::Effect) effectReturn = Page::Channel;
        };
        chInsert[k].onRightClick = [this, k] { slotMenu (chInstrument >= 0 ? instrumentSlot (chInstrument, k) : trackSlot (std::min (chTrack, kMixTracks - 1), k)); };   // (items 5 + 36)
        addChildComponent (chInsert[k]);
    }
    for (int s = 0; s < kSends; ++s)
    {
        chSend[s].labelChars = 7;
        chSend[s].valueChars = 5;
        chSend[s].defaultValue = 0.0f;
        chSend[s].onDragStart = [this, s]
        {
            if (onTouched && chTrack >= 0 && chTrack < kMixTracks) onTouched (kModStripBase + chTrack, 1 + s);
            chSendBlocked[s] = chTrack >= 0 && chTrack < kMixTracks && sendRaiseRefused (false, chTrack, s);   // (CP18 review s2, rule 1)
            if (! chSendBlocked[s]) proc.history.mixer ("TRACK " + juce::String (chTrack + 1) + " SEND " + (char) ('A' + s), true);
        };
        chSend[s].onChange = [this, s] (float v)
        {
            if (chTrack < 0 || chTrack >= kMixTracks) return;
            if (chSendBlocked[s] || (v > 0.0f && proc.song.mixer.ch[chTrack].send[s] <= 0.0f && sendRaiseRefused (false, chTrack, s))) { chSend[s].setValue (0.0f); return; }
            proc.withLock ([&] { proc.song.mixer.ch[chTrack].send[s] = v; });
        };
        chSend[s].onRightClick = [this, s]
        {
            if (chTrack < 0 || chTrack >= kMixTracks) return;
            const int tr = chTrack;
            std::vector<MenuItem> items { { "AUTOMATE (DRAW ITS ENVELOPE)", [this, tr, s] { if (onAutomate) onAutomate (kModStripBase + tr, 1 + s); } } };
            if (automationItems) for (auto& m : automationItems (kModStripBase + tr, 1 + s)) items.push_back (std::move (m));
            showMenu (juce::String ("SEND ") + (char) ('A' + s), std::move (items));
        };
        chPre[s].onClick = [this, s]
        {
            const bool pre = chPre[s].getToggleState();
            edit ("TRACK " + juce::String (chTrack + 1) + " SEND " + (char) ('A' + s) + (pre ? " PRE-FADER" : " POST-FADER"), false,
                  [this, s, pre] (MixerSettings& m) { m.ch[chTrack].sendPre[s] = pre; });
        };
        addChildComponent (chSend[s]);
        addChildComponent (chPre[s]);
    }
    chFader.labelChars = 6;
    chFader.valueChars = 7;
    chFader.defaultValue = FaderMeter::dbToPos (0.0f);
    chFader.format = [] (float v) { return FaderMeter::dbText (FaderMeter::posToDb (v)) + (FaderMeter::posToDb (v) > -59.9f ? " DB" : ""); };
    chFader.onDragStart = [this] { if (onTouched && chTrack >= 0 && chTrack < kMixTracks) onTouched (kModStripBase + chTrack, 0); proc.history.mixer ("TRK " + juce::String (chTrack + 1) + " FADER", true); };
    chFader.onRightClick = [this]
    {
        if (chTrack < 0 || chTrack >= kMixTracks) return;
        const int tr = chTrack;
        std::vector<MenuItem> items { { "AUTOMATE ITS VOLUME (DRAW THE ENVELOPE)", [this, tr] { if (onAutomate) onAutomate (kModStripBase + tr, 0); } } };
        if (automationItems) for (auto& m : automationItems (kModStripBase + tr, 0)) items.push_back (std::move (m));
        showMenu ("FADER", std::move (items));
    };
    chFader.onChange = [this] (float v)
    {
        float d = FaderMeter::posToDb (v);
        if (std::abs (d) < 0.25f) d = 0.0f;
        if (chTrack < kMixTracks) proc.withLock ([&] { proc.song.mixer.ch[chTrack].volumeDb = d; });
    };
    addChildComponent (chFader);

    // ---- automation
    learnTrackBox.labelChars = 6; learnTrackBox.valueChars = 1;
    learnTrackBox.onChange = [this] (int) { learner.cancel(); refresh(); };
    learnABtn.onClick = [this] { armLearn (0); };
    learnBBtn.onClick = [this] { armLearn (1); };
    chClearA.onClick = [this] { if (chTrack >= kMixTracks) return; edit ("TRACK " + juce::String (chTrack + 1) + " AUTO A CLEARED", false, [this] (MixerSettings& m) { m.trackAuto[chTrack][0] = AutoTarget {}; }); };
    chClearB.onClick = [this] { if (chTrack >= kMixTracks) return; edit ("TRACK " + juce::String (chTrack + 1) + " AUTO B CLEARED", false, [this] (MixerSettings& m) { m.trackAuto[chTrack][1] = AutoTarget {}; }); };
    for (auto* c : std::initializer_list<juce::Component*> { &learnABtn, &learnBBtn, &learnTrackBox, &chClearA, &chClearB })
        addChildComponent (c);

    // ---- effect page
    // plug-ins
    pluginBtn.setClickingTogglesState (false);
    pluginBtn.onClick = [this] { showPluginList (true); };
    rescanBtn.onClick = [this] { proc.pluginHost.startScan(); refreshPluginList(); };
    listCloseBtn.onClick = [this] { showPluginList (false); };
    pickCancelBtn.onClick = [this] { if (pickingEffect) { if (fxTiles.onCancel) fxTiles.onCancel(); } else showPluginList (false); };
    addChildComponent (pickCancelBtn);
    editPluginBtn.onClick = [this]
    {
        if (auto* pe = proc.pluginAt (fxSlot))
            proc.pluginHost.openEditor (pe->instance(), slotOwner (fxSlot) + " INSERT " + juce::String (insertOfSlot (fxSlot) + 1) + ": "
                                               + juce::String (proc.song.mixer.slot (fxSlot).pluginName));
        else if (onStatus) onStatus (polar() ? "THIS PLUG-IN ISN'T LOADED - RIGHT-CLICK ITS SLOT: REPLACE" : "THIS PLUG-IN ISN'T LOADED - PICK ANOTHER WITH PLUG-IN...");
    };
    pluginList.getNumRows = [this] { return (int) pluginChoices.size(); };
    pluginList.getRowText = [this] (int r) { return PluginSearchBar::rowText (pluginChoices[(size_t) r]); };
    pluginList.onClick = [this] (int r, const juce::MouseEvent& e)
    {
        pluginList.selected = r; pluginList.repaint();
        if (e.mods.isPopupMenu() && r >= 0 && r < (int) pluginChoices.size())
        {
            juce::Component::SafePointer<MixerPage> safe (this);
            const auto d = pluginChoices[(size_t) r];
            showMenu (d.name.toUpperCase(), { { PluginSearchBar::isFavourite (d) ? "REMOVE FROM FAVOURITES" : "ADD TO FAVOURITES",
                                                [safe, d] { if (safe) { PluginSearchBar::toggleFavourite (d); safe->refreshPluginList (true, prv::PluginHost::keyFor (d)); } } },
                                              { "LOAD IT", [safe, r] { if (safe) safe->choosePlugin (r); } } });
        }
    };
    pluginSearch.onChanged = [this] { refreshPluginList(); };
    pluginSearch.selected = [this]() -> const juce::PluginDescription* { return pluginList.selected >= 0 && pluginList.selected < (int) pluginChoices.size() ? &pluginChoices[(size_t) pluginList.selected] : nullptr; };
    addChildComponent (pluginSearch);
    addChildComponent (instSpectrum);
    pluginList.onDoubleClick = [this] (int r) { choosePlugin (r); };
    proc.pluginHost.onScanFinished = [this] { refreshPluginList(); if (onStatus) onStatus (proc.pluginHost.scanStatus()); };
    for (auto* c : std::initializer_list<juce::Component*> { &pluginBtn, &rescanBtn, &editPluginBtn, &listCloseBtn, &pluginList })
        addChildComponent (c);

    effectBtn.onClick = [this] { showEffectMenu(); };
    fxTiles.onChoose = [this] (int id) { setPickingEffect (false); chooseType ((FxType) id); };
    fxTiles.onCancel = [this] { setPickingEffect (false); refreshEffect(); resized(); if (onPageShown) onPageShown(); grabKeyboardFocus(); };
    addChildComponent (fxTiles);
    for (int k = 0; k < 2; ++k) { fxKind[k].setClickingTogglesState (false); addChildComponent (fxKind[k]); }
    fxKind[0].onClick = [this] { showEffectMenu(); };
    fxKind[1].onClick = [this] { setPickingEffect (false); showPluginList (true); };
    pluginList.paintPolarRow = [this] (juce::Graphics& g, int r, juce::Rectangle<float> rr) { if (r >= 0 && r < (int) pluginChoices.size()) PluginSearchBar::polarRow (g, rr, pluginChoices[(size_t) r], r == pluginList.selected); };
    presetBtn.onClick = [this] { showFxPresets (! fxPresetsShowing()); };
    presetBtn.onRightClick = [this] { showPresetMenu(); };   // (the quick menu: this effect's factory presets and yours)
    addChildComponent (effectBtn);
    addChildComponent (presetBtn);
    bypassBtn.onClick = [this]
    {
        // with LEARN armed, BYPASS is learned: the knob then switches the effect on and off
        if (learner.armed && learner.what != 2) { finishLearn (kAutoOnOff); refresh(); return; }
        toggleBypass (fxSlot);
    };
    defaultsBtn.onClick = [this]
    {
        const FxType type = proc.song.mixer.slot (fxSlot).type;
        if (type == FxType::Plugin)
        {
            // the plug-in starts again from its own defaults
            edit (slotOwner (fxSlot) + " " + juce::String (proc.song.mixer.slot (fxSlot).pluginName) + " DEFAULTS", false,
                  [this] (MixerSettings& m) { m.slot (fxSlot).pluginState.clear(); });
            proc.reloadMixerSlot (fxSlot);
            refresh();
            return;
        }
        edit (slotOwner (fxSlot) + " " + juce::String (fxName (type)) + " DEFAULTS", false,
              [this, type] (MixerSettings& m) { const bool b = m.slot (fxSlot).bypass; initFxSlot (m.slot (fxSlot), type); m.slot (fxSlot).bypass = b; });
    };
    addChildComponent (bypassBtn);
    addChildComponent (defaultsBtn);
    // (Mac feedback MF-001; POLAR) the MORPH FILTER's LFO SHAPE selector: a pick is one undo step on the slot's control
    lfoShape = std::make_unique<LfoShapeSelector>();
    lfoShape->onPick = [this] (int shape)
    {
        const auto& s = proc.song.mixer.slot (fxSlot);
        if (s.type != FxType::Morph) return;
        if (onTouched) onTouched (fxSlot, kMorphLfoShape);
        edit (slotOwner (fxSlot) + " MORPH FILTER LFO SHAPE " + juce::String (modWaveShapeName (shape)), false,
              [this, shape] (MixerSettings& m) { m.slot (fxSlot).p[kMorphLfoShape] = (float) shape / (float) (kMorphLfoShapes - 1); m.morphShapeOn = true; });
    };
    addChildComponent (*lfoShape);
    for (int i = 0; i < kFxParams; ++i)
    {
        param[i] = std::make_unique<PixSlider> ("");
        param[i]->labelChars = 10;
        param[i]->valueChars = 10;
        param[i]->onDragStart = [this, i]
        {
            if (onTouched) onTouched (fxSlot, i);
            const auto& s = proc.song.mixer.slot (fxSlot);
            const auto& ps = fxParams (s.type);
            if (i < (int) ps.size()) proc.history.mixer (slotOwner (fxSlot) + " " + juce::String (fxName (s.type)) + " " + juce::String (ps[(size_t) i].name), true);
        };
        param[i]->onChange = [this, i] (float v)
        {
            proc.withLock ([&] {
                auto& sl = proc.song.mixer.slot (fxSlot);
                sl.p[i] = v;
                if (i == kGateMode && tremoloGateOn (sl)) proc.song.mixer.gateOn = true;   // (Test Build 6, D7: the song's GATEs work from here)
                if (i == kMorphLfoShape && morphShapeSet (sl)) proc.song.mixer.morphShapeOn = true;   // (MF-001: its LFO SHAPEs play from here)
            });
            refreshEffect();
        };
        param[i]->format = [this, i] (float v)
        {
            const auto& s = proc.song.mixer.slot (fxSlot);
            float tmp[kFxParams];
            std::copy (s.p, s.p + kFxParams, tmp);
            tmp[i] = v;
            return juce::String (fxParamText (s.type, i, tmp));
        };
        paramToggle[i] = std::make_unique<PixButton> ("", true);
        paramToggle[i]->onClick = [this, i]
        {
            const bool on = paramToggle[i]->getToggleState();
            const auto& s = proc.song.mixer.slot (fxSlot);
            const auto& ps = fxParams (s.type);
            if (i >= (int) ps.size()) return;
            edit (slotOwner (fxSlot) + " " + juce::String (fxName (s.type)) + " " + juce::String (ps[(size_t) i].name) + (on ? " ON" : " OFF"), false,
                  [this, i, on] (MixerSettings& m) { m.slot (fxSlot).p[i] = on ? 1.0f : 0.0f; });
        };
        // (v0.86) right-click: AUTOMATE - its envelope in the AUTOMATION panel
        param[i]->onRightClick = [this, i]
        {
            const auto& s = proc.song.mixer.slot (fxSlot);
            const auto& ps = fxParams (s.type);
            if (i >= (int) ps.size() || ! ps[(size_t) i].target()) return;   // (Test Build 6: a setting - the GATE's mode - is never automated)
            const int slot = fxSlot;
            // (MOD-V4 B) MAP MODULATION first: the bank of whoever owns the insert (an instrument's insert: its bank; a track's, a group's, a
            // return's, the master's: the mixer bank)
            juce::Component::SafePointer<MixerPage> safe (this);
            std::vector<MenuItem> items = bankMenuItems (proc, slot, i, ModPage::targetName (proc, slot, i), [safe] (const juce::String& m) { if (safe) { if (safe->onStatus) safe->onStatus (m); safe->repaint(); } });
            items.push_back ({ "AUTOMATE (DRAW ITS ENVELOPE)", [this, slot, i] { if (onAutomate) onAutomate (slot, i); } });
            if (automationItems) for (auto& m : automationItems (slot, i)) items.push_back (std::move (m));
            for (auto& m : modulationItems (slot, i)) items.push_back (std::move (m));   // (D8, item 33: a modulation source too)
            showMenu (juce::String (ps[(size_t) i].name), std::move (items));
        };
        setModTarget (*param[i], [this, i] (juce::Point<float>) -> ModTargetRef   // (PW.6: a dock tab dropped on it)
        {
            const auto& ps = fxParams (proc.song.mixer.slot (fxSlot).type);
            if (i >= (int) ps.size() || ! ps[(size_t) i].target()) return {};
            return { fxSlot, i, ModPage::targetName (proc, fxSlot, i), {} };
        });
        param[i]->onRingDrag = [this, i] (float total, bool first) -> juce::String   // (MOD-V4 B: the ring - the dock's source on this control)
        {
            const auto& ps = fxParams (proc.song.mixer.slot (fxSlot).type);
            if (i >= (int) ps.size() || ! ps[(size_t) i].target()) return {};
            return ringDragBank (proc, fxSlot, i, ModPage::targetName (proc, fxSlot, i), total, first);
        };
        addChildComponent (*param[i]);
        addChildComponent (*paramToggle[i]);
    }
    // (Test Build 4, PG-022) the FX page: its slots (4 since mixer stage 6), DETACH / ATTACH, SIGNAL PATH, the plug-in's editor in the page
    for (int k = 0; k < kChannelInserts; ++k)
    {
        fxTabBtn[k].setClickingTogglesState (false);
        fxTabBtn[k].onClick = [this, k] { if (! pickingEffect && ! browsingPlugins && tabSlot (k) >= 0) { if (fxView()) openInstrumentFx (chInstrument, k); else openEffect (tabSlot (k)); } };
        fxTabBtn[k].onRightClick = [this, k] { if (tabSlot (k) >= 0) slotMenu (tabSlot (k)); };   // (items 5 + 36)
        // (PW.8 D, docs/design/approved-polar-direct-insert-loading-2026-12-26) an empty one double-clicked: the effects to load into it
        fxTabBtn[k].onDoubleClick = [this, k] { if (polar() && tabSlot (k) == fxSlot) loadIntoEmpty(); };
        addChildComponent (fxTabBtn[k]);
    }
    detachBtn.onClick = [this] { setDetached (PluginEditorArea::floatingOnly ? true : ! slotDetached (fxSlot)); };   // (M-9: OPEN - its window, where it was)
    detachBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Outline);   // (Feature Update 5: an outlined action, never "selected")
    detachBtn.setTooltip (PluginEditorArea::floatingOnly ? "THE PLUG-IN'S OWN EDITOR, IN ITS OWN WINDOW: OPENS IT, OR BRINGS IT TO THE FRONT. THE PLUG-IN KEEPS ITS SETTINGS" : "THE PLUG-IN'S OWN EDITOR IN ITS OWN WINDOW (DETACH) OR IN THIS PAGE (ATTACH) - THE PLUG-IN KEEPS ITS SETTINGS");
    sigPathBtn.onClick = [this] { setSignalPathOpen (! sigOpen); };
    addChildComponent (detachBtn);
    addChildComponent (sigPathBtn);
    expandBtn.setClickingTogglesState (false);
    expandBtn.setTooltip ("MORE ROOM FOR THE PLUG-IN'S EDITOR: THE EFFECT, DEFAULTS, LEARN AND SPECTRUM ROWS FOLD AWAY (BYPASS MOVES UP) - AGAIN: THE PAGE AS IT WAS");
    expandBtn.onClick = [this] { setEditorExpanded (! expanded); };
    addChildComponent (expandBtn);
    // (TB4 owner feedback, NEW-037 / NEW-038) the plug-in's own editor: the shared editor area. Its place is the FX slot
    // shown (none while picking a plug-in); it comes up by itself when the slot's plug-in is loaded, replaced or reloaded
    addChildComponent (editorArea);
    editorArea.currentPlace = [this] { return fxView() ? fxSlot : -1; };   // (shown only for a plug-in, not while picking one)
    editorArea.instanceAt = [this] (int slot) -> juce::AudioPluginInstance*
    {
        if (slot < 0 || slot >= kTotalSlots || proc.song.mixer.slot (slot).type != FxType::Plugin) return nullptr;
        auto* pe = proc.pluginAt (slot);
        return pe != nullptr ? &pe->instance() : nullptr;
    };
    editorArea.titleFor = [this] (int slot)
    {
        return slotOwner (slot) + " INSERT " + juce::String (insertOfSlot (slot) + 1) + ": " + juce::String (proc.song.mixer.slot (slot).pluginName);
    };
    paramList.onOpenWindow = [this] { openPluginWindow (fxSlot); };
    paramList.onAutomate = [this] (int target, int param) { if (onAutomate) onAutomate (target, param); };
    paramList.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    addChildComponent (paramList);
    editorArea.onStateChanged = [this]
    {
        detachBtn.setButtonText (detachText());
        resized(); repaint();
    };
    // (Test Build 5 review, NEW-040 / NEW-041) an editor too big for the page tries the expanded view (EXPAND) before its window
    editorArea.canExpand = [this] { return ! polar() && ! expanded && fxView() && ! browsingPlugins && proc.song.mixer.slot (fxSlot).type == FxType::Plugin; };
    editorArea.expandPage = [this] (bool on) { setEditorExpanded (on); };

    showStrips();
}

MixerPage::~MixerPage()
{
    editorArea.stop();   // (its editor and the windows it opened go now, while this page is whole)
    proc.pluginHost.onScanFinished = nullptr;   // (the processor outlives this window)
}

template <typename Fn> bool MixerPage::edit (const juce::String& label, bool merge, Fn&& fn, bool effectsChanged)
{
    // (CP18 review s2, rule 1) a step that can change the routing or the duck - a key, a menu, a paste, a reset - is tried on a copy first:
    // one that would make a group duck dip a path twice or duck its own trigger isn't made (no undo step) and the status says why and what
    // to change. (A drag of a knob - merge - changes levels only: a send raised from zero is checked where it's dragged)
    if (! merge)
    {
        auto probe = std::make_unique<MixerSettings> (proc.song.mixer);
        fn (*probe);
        juce::String why;
        duckrules::Conflict c;
        if (duckRefused (*probe, why, &c)) { sayDuck ("NOT CHANGED: ", *probe, c); refresh(); return false; }
    }
    proc.capturePluginStates();   // so undo brings plug-ins back as they were
    proc.history.mixer (label, merge);
    proc.withLock ([&] { fn (proc.song.mixer); });
    if (effectsChanged) proc.updateMixerEffects();
    refresh();
    return true;
}

// (CP18 review s2, rule 1) a send raised from zero (a strip's or a channel page's): the route it adds checked first; refused - the status says
// why and what to change, and the send stays at zero
bool MixerPage::sendRaiseRefused (bool group, int index, int s)
{
    if (s < 0 || s >= kSends) return false;
    const auto& now = proc.song.mixer;
    if ((group ? now.group[index].send[s] : now.ch[index].send[s]) > 0.0f) return false;   // (already a route)
    if (now.duck.groupsNow() == 0) return false;
    auto probe = std::make_unique<MixerSettings> (now);
    (group ? probe->group[index].send[s] : probe->ch[index].send[s]) = 0.5f;
    juce::String why;
    duckrules::Conflict c;
    if (! duckRefused (*probe, why, &c)) return false;
    sayDuck ("NOT RAISED: ", *probe, c);
    return true;
}

bool MixerPage::duckRefused (const MixerSettings& after, juce::String& why, duckrules::Conflict* conflict) const
{
    if (after.duck.groupsNow() == 0 && proc.song.mixer.duck.groupsNow() == 0) return false;   // (only group ducks can break rule 1)
    const uint32_t mt = proc.song.laneMovedTrackSends() | duckrules::modMovedTrackSends (after);
    const uint32_t mg = proc.song.laneMovedGroupSends() | mixroute::modMovedSends (after);
    duckrules::Conflict c;
    if (duckrules::check (after, mt, mg, &c)) return false;
    if (! duckrules::check (proc.song.mixer, proc.song.movedTrackSends(), proc.song.movedGroupSends())) return false;   // (already so - not this step's doing)
    why = juce::String (duckrules::explain (after, c));
    if (conflict != nullptr) *conflict = c;
    return true;
}

void MixerPage::sayDuck (const juce::String& prefix, const MixerSettings& m, const duckrules::Conflict& c)
{
    duckWhy = prefix + juce::String (duckrules::explain (m, c));
    if (onStatus) onStatus (prefix + juce::String (duckrules::headline (m, c)) + (duckOn ? " - WHY AND WHAT TO DO: UNDER THE DUCK PANEL" : " - WHY AND WHAT TO DO: OPEN DUCK"));
    resized(); repaint();
}

void MixerPage::sayDuckNotes (const juce::String& notes)
{
    duckWhy = notes;
    if (onStatus) onStatus (notes.upToFirstOccurrenceOf (":", false, false) + (duckOn ? " - WHY: UNDER THE DUCK PANEL" : " - WHY: OPEN DUCK"));
    resized(); repaint();
}

void MixerPage::editMixer (const juce::String& label, bool merge, std::function<void (MixerSettings&)> fn, bool effectsChanged)
{
    edit (label, merge, [&fn] (MixerSettings& m) { fn (m); }, effectsChanged);
}

void MixerPage::addMacroTarget (int k, int slot, int param)
{
    if (chInstrument < 0 || k < 0 || k >= kInstMacros) return;
    const int ins = chInstrument;
    auto& im = proc.song.mixer.instMacro[ins][k];
    int free = -1;
    for (int j = 0; j < kInstMacroRoutes; ++j)
    {
        if (im.route[j].valid() && im.route[j].target == slot && im.route[j].param == param && fxid::ofCurrent (proc.song.mixer, slot, im.route[j].fxId)) return;
        if (free < 0 && ! im.route[j].valid()) free = j;
    }
    if (free < 0) { if (onStatus) onStatus ("MACRO " + juce::String (k + 1) + " HAS 4 TARGETS - REMOVE ONE FIRST"); return; }
    ModRoute r;
    r.target = slot; r.param = param; r.amount = 1.0f;
    const auto vals = slotParamValues (slot);
    r.base = param < (int) vals.size() ? vals[(size_t) param] : 0.5f;
    r.name = ModPage::targetName (proc, slot, param).toStdString();
    proc.withLock ([&] { r.fxId = fxid::bindNow (proc.song, slot); });   // (CP8 review B: bound to the effect chosen now)
    edit ("INSTRUMENT MACRO " + juce::String (k + 1) + " > " + juce::String (r.name), false, [ins, k, free, r] (MixerSettings& m) { m.instMacro[ins][k].route[free] = r; });
    if (onStatus) onStatus ("MACRO " + juce::String (k + 1) + " NOW TURNS " + juce::String (r.name) + " (UP FROM WHERE IT'S SET)");
}

void MixerPage::showMacroMenu (int k)
{
    if (chInstrument < 0) return;
    const int ins = chInstrument;
    juce::Component::SafePointer<MixerPage> safe (this);
    std::vector<MenuItem> items;
    // add: one of the instrument's own effects, then its control
    for (int s = 0; s < kInstInserts; ++s)
    {
        const int slot = instrumentSlot (ins, s);
        const auto& fs = proc.song.mixer.slot (slot);
        if (fs.type == FxType::None) continue;
        const juce::String owner = "INSERT " + juce::String (s + 1) + ": " + (fs.type == FxType::Plugin ? juce::String (fs.pluginName).toUpperCase() : juce::String (fxName (fs.type)));
        items.push_back ({ "ADD " + owner + "...", [safe, k, slot, owner]
        {
            if (! safe) return;
            std::vector<MenuItem> ps;
            const auto& sl = safe->proc.song.mixer.slot (slot);
            if (sl.type == FxType::Plugin)
            {
                if (auto* pe = safe->proc.pluginAt (slot))
                    for (int i = 0; i < pe->instance().getParameters().size() && i < 16; ++i)
                        ps.push_back ({ prv::PluginHost::parameterName (pe->instance(), i).toUpperCase(), [safe, k, slot, i] { if (safe) safe->addMacroTarget (k, slot, i); } });
            }
            else
                for (int i = 0; i < (int) fxParams (sl.type).size(); ++i)
                    if (fxParams (sl.type)[(size_t) i].target())   // (Test Build 6: not the GATE's steps or mode)
                        ps.push_back ({ juce::String (fxParams (sl.type)[(size_t) i].name), [safe, k, slot, i] { if (safe) safe->addMacroTarget (k, slot, i); } });
            showMenu (owner, std::move (ps));
        } });
    }
    // the ones it has: turn the other way, or remove
    const auto& im = proc.song.mixer.instMacro[ins][k];
    for (int j = 0; j < kInstMacroRoutes; ++j)
    {
        if (! im.route[j].valid()) continue;
        const juce::String n (im.route[j].name);
        items.push_back ({ n + "...", [safe, ins, k, j, n]
        {
            showMenu (n, { { "TURN IT THE OTHER WAY", [safe, ins, k, j] { if (safe) safe->edit ("INSTRUMENT MACRO AMOUNT", false, [ins, k, j] (MixerSettings& m) { m.instMacro[ins][k].route[j].amount = -m.instMacro[ins][k].route[j].amount; }); } },
                           { "REMOVE IT", [safe, ins, k, j] { if (safe) safe->edit ("INSTRUMENT MACRO REMOVE", false, [ins, k, j] (MixerSettings& m)
                               {
                                   auto& r = m.instMacro[ins][k].route;
                                   for (int x = j; x + 1 < kInstMacroRoutes; ++x) r[x] = r[x + 1];
                                   r[kInstMacroRoutes - 1] = ModRoute {};
                               }); } } });
        } });
    }
    if (items.empty()) { if (onStatus) onStatus ("PUT AN EFFECT IN ONE OF THE INSTRUMENT'S INSERTS FIRST - A MACRO TURNS ITS CONTROLS"); return; }
    showMenu ("MACRO " + juce::String (k + 1), std::move (items));
}

void MixerPage::showMods (int mod)
{
    if (mod >= 0) modPage->select (mod);
    currentPage = Page::Mods;
    updateVisibility();
    refresh();
}

void MixerPage::modulate()
{
    if (learner.armed && learner.what == 2) { learner.cancel(); refresh(); if (onStatus) onStatus ("MODULATE CANCELLED"); return; }
    const auto& s = proc.song.mixer.slot (fxSlot);
    if (s.type == FxType::None) { if (onStatus) onStatus ("PICK AN EFFECT FIRST"); refresh(); return; }
    if (s.type == FxType::Plugin && ! proc.pluginLoaded (fxSlot)) { if (onStatus) onStatus ("THE PLUG-IN ISN'T LOADED"); refresh(); return; }
    const int slot = fxSlot;
    learner.arm (2, [this, slot] { return slotParamValues (slot); });
    if (s.type == FxType::Plugin) editPluginBtn.onClick();
    if (onStatus) onStatus ("NOW MOVE THE CONTROL MOD " + juce::String (modPage->selected() + 1) + " SHOULD MOVE"
                            + juce::String (s.type == FxType::Plugin ? " (IN THE PLUG-IN'S WINDOW)" : "") + " - MODULATE AGAIN CANCELS");
    refresh();
}

juce::String MixerPage::slotOwner (int slot)
{
    const auto p = slotPlace (slot);   // (mixer stage 6: the groups' too, and inserts 4-8)
    switch (p.owner)
    {
        case SlotOwner::Instrument: return "INSTRUMENT " + juce::String::toHexString (p.index + 1).toUpperCase().paddedLeft ('0', 2);
        case SlotOwner::Track:      return "TRACK " + juce::String (p.index + 1);
        case SlotOwner::Return:     return juce::String ("SEND ") + (char) ('A' + p.index);
        case SlotOwner::Group:      return "GROUP " + juce::String (p.index + 1);
        default:                    return "MASTER";
    }
}

void MixerPage::setTrackPan (int track, int pan, bool merge)
{
    proc.history.settings ("TRACK " + juce::String (track + 1) + " PAN", merge);
    proc.withLock ([&] { proc.song.trackPan[track] = pan; });
    refresh();
}

bool MixerPage::toggleTrackGroup (int track, int g)
{
    // (item 13, owner testing 22 Dec 2026) the track's one destination: group g, or - when it already goes there - the master. One undo
    // step; the mixer moves the sound over without a click (its routing transitions), with its delay compensation; SOLO follows
    if (track < 0 || track >= kMixTracks || g < 0 || g >= kGroups) return false;
    const int dest = proc.song.mixer.trackDest[track] == g + 1 ? 0 : g + 1;
    std::string why;
    MixerSettings probe = proc.song.mixer;
    const juce::String who = "TRACK " + juce::String (track + 1);
    if (! mixroute::setTrackDest (probe, track, dest, &why)) { if (onStatus) onStatus (who + ": REFUSED - " + juce::String (why)); return false; }
    { juce::String dw; duckrules::Conflict c; if (duckRefused (probe, dw, &c)) { sayDuck ("NOT MOVED: ", probe, c); refresh(); return false; } }   // (CP18 review s2, rule 1)
    const juce::String what = who + " GOES TO " + juce::String (mixroute::destName (proc.song.mixer, dest));
    proc.history.mixer (what);
    proc.withLock ([&] { mixroute::setTrackDest (proc.song.mixer, track, dest); });
    proc.applyMuteSolo();   // (what a group SOLO reaches may have changed)
    refresh();
    if (onStatus) onStatus (what + (dest > 0 ? " - ITS ONLY OUTPUT (NOT A COPY); CLICK IT AGAIN FOR THE MASTER" : juce::String()));
    return true;
}

void MixerPage::toggleMute (int track)
{
    proc.muteSolo.toggleMute (track);   // (mixer stage 9: the track's own MUTE, kept apart from SOLO)
    proc.applyMuteSolo();
    refresh();
}

void MixerPage::toggleSolo (int track)
{
    // (mixer stage 9) SOLO, as on the track headers: that track alone (again: no solo); CMD / CTRL adds or removes it. Through groups,
    // DAW-style: its groups and the master stay heard; leaving SOLO brings the MUTEs back as they were (MuteSolo.h)
    proc.muteSolo.toggleTrackSolo (track, juce::ModifierKeys::currentModifiers.isCommandDown() || juce::ModifierKeys::currentModifiers.isCtrlDown());
    proc.applyMuteSolo();
    refresh();
}

void MixerPage::toggleBypass (int slot)
{
    const auto& s = proc.song.mixer.slot (slot);
    if (s.type == FxType::None) { if (onStatus) onStatus ("EMPTY SLOT - CLICK IT TO PICK AN EFFECT"); return; }
    const bool by = ! s.bypass;
    proc.withLock ([&] { proc.player.mixer().clearOnOff (slot); });   // (the button wins over V / J switching)
    edit (slotOwner (slot) + " " + juce::String (fxName (s.type)) + (by ? " BYPASSED" : " ON"), false,
          [slot, by] (MixerSettings& m) { m.slot (slot).bypass = by; });
}

std::vector<MenuItem> MixerPage::slotMenuItems (int slot)
{
    // (Production Workflow items 5 + 36) the shared FX-slot menu for a slot shown on this page (the channel's inserts, the effect tabs)
    const juce::String who = slotOwner (slot) + " INSERT " + juce::String (insertOfSlot (slot) + 1);
    juce::Component::SafePointer<MixerPage> safe (this);
    FxSlotMenuHooks h;
    h.open = [safe] (int sl) { if (safe != nullptr) safe->openEffect (sl); };
    h.replace = [safe] (int sl) { if (safe != nullptr) safe->replaceEffect (sl); };
    h.presets = [safe] (int sl) { if (safe != nullptr) safe->effectPresets (sl); };
    h.modulation = h.open;
    h.status = [safe] (const juce::String& m) { if (safe != nullptr && safe->onStatus) safe->onStatus (m); };
    h.changed = [safe] { if (safe != nullptr) safe->refresh(); };
    return fxSlotMenuItems (proc, slot, who, std::move (h));
}
void MixerPage::slotMenu (int slot) { showMenu (slotOwner (slot) + " INSERT " + juce::String (insertOfSlot (slot) + 1), slotMenuItems (slot)); }

// (PW6-C03, owner 24 Dec 2026) an insert's key, wherever it is: empty - the effects to choose from; a built-in - its controls; a VST / AU -
// its own window, opened or brought to the front, the mixer staying where it is; SHIFT - Paula's page for it (its dials, its modulation).
// BYPASS, REMOVE and the rest are on its right-click
void MixerPage::clickInsert (int slot, bool shift)
{
    const auto& s = proc.song.mixer.slot (slot);
    if (s.type == FxType::None) { replaceEffect (slot); return; }
    if (s.type == FxType::Plugin && ! shift)
    {
        if (openPluginWindow (slot)) return;
        if (onStatus) onStatus (juce::String (s.pluginName).toUpperCase() + " ISN'T LOADED: " + proc.pluginHost.lastError (s.pluginKey));
    }
    openEffect (slot);
}

bool MixerPage::openPluginWindow (int slot)
{
    auto* inst = proc.pluginAt (slot);
    if (inst == nullptr) return false;
    if (isInstrumentSlot (slot) && fxView() && slot == fxSlot) { setDetached (true); return true; }   // (its page keeps the window with it)
    proc.pluginHost.openEditor (inst->instance(), slotOwner (slot) + " " + juce::String (insertOfSlot (slot) + 1) + ": " + juce::String (proc.song.mixer.slot (slot).pluginName));
    if (onStatus) onStatus (juce::String (proc.song.mixer.slot (slot).pluginName).toUpperCase() + ": ITS WINDOW IS IN FRONT (SHIFT-CLICK: ITS DIALS AND MODULATION HERE)");
    return true;
}

// (PW.8 D) the slots of the insert page shown, whoever they belong to (POLAR; another skin: an instrument's, as before)
int MixerPage::tabCount() const { return currentPage != Page::Effect ? 0 : fxView() ? kInstInserts : polar() ? insertCount (slotPlace (fxSlot).owner) : 0; }
int MixerPage::tabSlot (int k) const { if (k < 0 || k >= tabCount()) return -1; const auto p = slotPlace (fxSlot); return slotNumber (p.owner, p.index, k); }
bool MixerPage::emptySlotShown() const { return polar() && currentPage == Page::Effect && ! pickingEffect && ! browsingPlugins && ! fxPresetsShowing() && proc.song.mixer.slot (fxSlot).type == FxType::None; }
bool MixerPage::loadIntoEmpty() { if (! emptySlotShown()) return false; showEffectMenu(); return true; }

void MixerPage::replaceEffect (int slot) { openEffect (slot); showEffectMenu(); }   // (items 5 + 36: the slot menu's REPLACE...)
void MixerPage::effectPresets (int slot) { openEffect (slot); showPresetMenu(); }   // (... and PRESETS)

void MixerPage::setPickingEffect (bool on)
{
    pickingEffect = on; fxTiles.setVisible (on);
    for (int k = 0; k < 2; ++k) { fxKind[k].setVisible (polar() && (on || browsingPlugins)); fxKind[k].setToggleState (k == (on ? 0 : 1), juce::dontSendNotification); }
    if (on) { browsingPlugins = false; resized(); refreshEffect(); if (onPageShown) onPageShown(); fxTiles.toFront (false); for (auto& b : fxKind) b.toFront (false); fxTiles.grabKeyboardFocus(); }
}

void MixerPage::showEffectMenu()
{
    if (polar())
    {
        std::vector<TilePage::Tile> tiles;
        for (int c = 0; c < (int) FxCategory::Count; ++c) for (auto t : fxTypesIn ((FxCategory) c)) tiles.push_back ({ juce::String (fxName (t)), juce::String (fxCategoryName ((FxCategory) c)) + ": " + effectInfo (t), (int) t });
        tiles.push_back ({ "EMPTY", "NO EFFECT IN THIS INSERT", (int) FxType::None });
        fxTiles.open (std::move (tiles), (int) proc.song.mixer.slot (fxSlot).type, "BUILT-IN EFFECTS", "LOAD EFFECT", "SEARCH EFFECTS");
        setPickingEffect (true); return;
    }
    juce::Component::SafePointer<MixerPage> safe (this);
    std::vector<MenuItem> groups;
    for (int c = 0; c < (int) FxCategory::Count; ++c)
    {
        const auto cat = (FxCategory) c;
        groups.push_back ({ juce::String (fxCategoryName (cat)) + "...", [safe, cat]
        {
            if (! safe) return;
            std::vector<MenuItem> items;
            for (auto t : fxTypesIn (cat))
                items.push_back ({ effectInfo (t), [safe, t] { if (safe) safe->chooseType (t); } });
            showMenu (juce::String (fxCategoryName (cat)), std::move (items));
        } });
    }
    groups.push_back ({ "PLUG-IN (VST3 / AU)...", [safe] { if (safe) safe->showPluginList (true); } });
    groups.push_back ({ "EMPTY (NO EFFECT)", [safe] { if (safe) safe->chooseType (FxType::None); } });
    showMenu ("EFFECT FOR " + slotOwner (fxSlot) + " INSERT " + juce::String (insertOfSlot (fxSlot) + 1), std::move (groups));
}

void MixerPage::showPresetMenu()
{
    const auto type = proc.song.mixer.slot (fxSlot).type;
    if (! isBuiltinFx (type)) return;
    juce::Component::SafePointer<MixerPage> safe (this);
    std::vector<MenuItem> items;
    for (const auto& pr : fxFactoryPresets (type))
        items.push_back ({ juce::String (pr.name), [safe, pr] { if (safe) safe->applyPreset (pr); } });
    const auto mine = fxpresets::mine (type);
    for (const auto& pr : mine)
        items.push_back ({ "MY " + juce::String (pr.name), [safe, pr] { if (safe) safe->applyPreset (pr); } });
    items.push_back ({ "SAVE THESE SETTINGS AS MY PRESET...", [safe]
    {
        if (! safe) return;
        auto* w = new juce::AlertWindow ("My preset", "A name for these settings", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", "MY " + juce::String (fxName (safe->proc.song.mixer.slot (safe->fxSlot).type)));
        w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
        {
            if (r == 1 && safe) safe->saveMyPreset (w->getTextEditorContents ("name"));
        }), true);
    } });
    if (! mine.empty())
        items.push_back ({ "DELETE ONE OF MY PRESETS...", [safe, mine, type]
        {
            std::vector<MenuItem> del;
            for (const auto& pr : mine)
                del.push_back ({ juce::String (pr.name), [safe, pr, type]
                {
                    fxpresets::remove (type, pr.name);
                    if (safe && safe->onStatus) safe->onStatus ("PRESET \"" + juce::String (pr.name) + "\" DELETED");
                } });
            showMenu ("DELETE WHICH PRESET?", std::move (del));
        } });
    showMenu (juce::String (fxName (type)) + " PRESETS", std::move (items));
}

// ---------------------------------------------------------------- (Test Build 6, WP10 / WP11) the FX preset browser
void MixerPage::fillFxBrowser()
{
    const auto type = proc.song.mixer.slot (fxSlot).type;
    std::vector<PresetBrowser::Item> items;
    const auto& lib = fxLibrary();
    for (int i = 0; i < (int) lib.size(); ++i)
    {
        const auto& pr = lib[(size_t) i];
        PresetBrowser::Item it;
        it.name = pr.name; it.category = pr.category; it.description = pr.description; it.index = i;
        it.group = fxName (pr.type);
        it.suits = juce::String (fxName (pr.type));
        juce::String badge;
        if (! pr.mods.empty())
        {
            badge = "+" + juce::String ((int) pr.mods.size()) + " MODULATOR" + (pr.mods.size() > 1 ? "S" : "") + " (";
            for (size_t k = 0; k < pr.mods.size(); ++k) badge += (k ? ", " : "") + juce::String (modSourceName (pr.mods[k].source));
            badge += ")";
        }
        if (pr.type != type) badge = juce::String (fxName (pr.type)) + (badge.isEmpty() ? juce::String() : " " + badge);
        it.badge = badge;
        items.push_back (it);
    }
    const auto mine = fxpresets::all();
    for (int i = 0; i < (int) mine.size(); ++i)
    {
        PresetBrowser::Item it;
        it.name = mine[(size_t) i].name; it.category = "MINE"; it.mine = true; it.index = i;
        it.group = fxName (mine[(size_t) i].type);
        it.description = "Your " + juce::String (fxName (mine[(size_t) i].type)) + " settings";
        if (mine[(size_t) i].type != type) it.badge = fxName (mine[(size_t) i].type);
        items.push_back (it);
    }
    juce::StringArray cats;
    for (const auto& c : fxLibraryCategories()) cats.add (c);
    fxBrowser->open ("FX PRESETS - " + slotOwner (fxSlot) + " INSERT " + juce::String (insertOfSlot (fxSlot) + 1) + (isBuiltinFx (type) ? " (" + juce::String (fxName (type)) + ")" : juce::String()),
                     std::move (items), cats, true, isBuiltinFx (type) ? juce::String (fxName (type)) : juce::String());
    if (! isBuiltinFx (type)) fxBrowser->setAllGroups (true);
}

void MixerPage::showFxPresets (bool show)
{
    if (show)
    {
        if (fxBrowser == nullptr)
        {
            fxBrowser = std::make_unique<PresetBrowser>();
            fxBrowser->onClose = [this] { showFxPresets (false); };
            fxBrowser->onLoad = [this] (const PresetBrowser::Item& it)
            {
                if (it.mine)
                {
                    const auto mine = fxpresets::all();
                    endAudition (true);
                    if (it.index >= 0 && it.index < (int) mine.size()) applyPreset (mine[(size_t) it.index]);
                }
                else loadLibraryPreset (it.index);
                showFxPresets (false);
            };
            fxBrowser->onAudition = [this] (const PresetBrowser::Item& it)
            {
                if (it.mine) return;
                auditionLibraryPreset (it.index);
            };
            fxBrowser->onSaveMine = [this]
            {
                const auto type = proc.song.mixer.slot (fxSlot).type;
                if (! isBuiltinFx (type)) { if (onStatus) onStatus ("PICK AN EFFECT FIRST - THERE IS NOTHING TO SAVE"); return; }
                juce::Component::SafePointer<MixerPage> safe (this);
                auto* w = new juce::AlertWindow ("My preset", "A name for these settings", juce::MessageBoxIconType::NoIcon);
                w->addTextEditor ("name", "MY " + juce::String (fxName (type)));
                w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
                w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
                w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
                {
                    if (r == 1 && safe) { safe->endAudition (true); safe->saveMyPreset (w->getTextEditorContents ("name")); if (safe->fxPresetsShowing()) safe->fillFxBrowser(); }
                }), true);
            };
            fxBrowser->onDelete = [this] (const PresetBrowser::Item& it)
            {
                const auto mine = fxpresets::all();
                if (it.index >= 0 && it.index < (int) mine.size()) fxpresets::remove (mine[(size_t) it.index].type, mine[(size_t) it.index].name);
                if (onStatus) onStatus ("PRESET \"" + it.name + "\" DELETED");
                fillFxBrowser();
            };
            addChildComponent (*fxBrowser);
        }
        fillFxBrowser();
        fxBrowser->setVisible (true);
        fxBrowser->toFront (false);
        resized();
        if (onPageShown) onPageShown();
        fxBrowser->grabKeyboardFocus();
        if (onStatus) onStatus ("FX PRESETS: TYPE TO SEARCH, PICK A STYLE, SPACE OR AUDITION TO HEAR ONE HERE, ENTER OR LOAD TO KEEP IT; ESC CLOSES");
    }
    else if (fxBrowser != nullptr && fxBrowser->isVisible())
    {
        endAudition (true);
        fxBrowser->setVisible (false);
        if (onPageShown) onPageShown();
        grabKeyboardFocus();
        resized();
        refresh();
    }
}

bool MixerPage::fxPresetsShowing() const { return fxBrowser != nullptr && fxBrowser->isVisible(); }

void MixerPage::endAudition (bool restore)
{
    if (auditionSlot < 0) return;
    if (restore)
    {
        const int slot = auditionSlot;
        const auto backup = auditionBackup;
        const bool gate = auditionGateOn;
        const bool morph = auditionMorphOn;
        proc.withLock ([&] { proc.song.mixer.slot (slot) = backup; proc.song.mixer.gateOn = gate; proc.song.mixer.morphShapeOn = morph; });
        proc.updateMixerEffects();
    }
    auditionSlot = -1;
    resized();
    refresh();
}

void MixerPage::auditionLibraryPreset (int i)
{
    const auto& lib = fxLibrary();
    if (i < 0 || i >= (int) lib.size()) return;
    const auto& pr = lib[(size_t) i];
    if (auditionSlot != fxSlot)
    {
        endAudition (true);
        auditionSlot = fxSlot;
        auditionBackup = proc.song.mixer.slot (fxSlot);
        auditionGateOn = proc.song.mixer.gateOn;
        auditionMorphOn = proc.song.mixer.morphShapeOn;
    }
    // the controls only, in place: no undo step and no modulators (LOAD brings those)
    const bool typeChanged = proc.song.mixer.slot (fxSlot).type != pr.type;
    proc.withLock ([&] { applyFxPreset (proc.song.mixer.slot (fxSlot), pr.controls()); if (tremoloGateOn (proc.song.mixer.slot (fxSlot))) proc.song.mixer.gateOn = true;
                         if (morphShapeSet (proc.song.mixer.slot (fxSlot))) proc.song.mixer.morphShapeOn = true; });
    (void) typeChanged;
    proc.updateMixerEffects();
    refresh();
    if (onStatus) onStatus ("AUDITION: " + juce::String (fxName (pr.type)) + " " + juce::String (pr.name) + (pr.mods.empty() ? juce::String() : " (ITS MOVEMENT COMES WITH LOAD)")
                            + " - LOAD KEEPS IT, CLOSE PUTS THE SLOT BACK");
}

void MixerPage::loadLibraryPreset (int i)
{
    const auto& lib = fxLibrary();
    if (i < 0 || i >= (int) lib.size()) return;
    const auto& pr = lib[(size_t) i];
    endAudition (true);
    const int slot = fxSlot;
    const bool typeChanged = proc.song.mixer.slot (slot).type != pr.type;
    const std::string owner = slotOwner (slot).toStdString();
    const int notes = isTrackSlot (slot) ? trackOfSlot (slot) : -1;
    FxLibraryLoad res;
    edit (slotOwner (slot) + " " + juce::String (fxName (pr.type)) + " PRESET " + juce::String (pr.name), false,
          [&] (MixerSettings& m) { res = loadFxLibraryPreset (m, slot, pr, owner, notes); }, true);
    (void) typeChanged;
    resized();
    refresh();
    juce::String msg = juce::String (fxName (pr.type)) + ": " + juce::String (pr.name);
    if (res.taken > 0)
    {
        msg += " - WITH ";
        for (size_t k = 0; k < res.modulators.size(); ++k) msg += (k ? ", MOD " : "MOD ") + juce::String (res.modulators[k] + 1);
        msg += " (ON THE MODULATION SECTION BELOW)";
    }
    if (res.notice.size() > 0) msg += " - " + juce::String (res.notice);
    if (onStatus) onStatus (msg);
}

void MixerPage::applyPreset (const FxPreset& pr)
{
    if (! isBuiltinFx (pr.type)) return;
    edit (slotOwner (fxSlot) + " " + juce::String (fxName (pr.type)) + " PRESET " + juce::String (pr.name), false,
          [this, pr] (MixerSettings& m) { applyFxPreset (m.slot (fxSlot), pr); if (tremoloGateOn (m.slot (fxSlot))) m.gateOn = true; if (morphShapeSet (m.slot (fxSlot))) m.morphShapeOn = true; },
          proc.song.mixer.slot (fxSlot).type != pr.type);
    if (onStatus) onStatus (juce::String (fxName (pr.type)) + ": " + juce::String (pr.name));
    resized();
    refresh();
}

void MixerPage::saveMyPreset (const juce::String& name)
{
    const auto& s = proc.song.mixer.slot (fxSlot);
    if (! isBuiltinFx (s.type) || name.trim().isEmpty()) return;
    const auto pr = fxpresets::fromSlot (s, name);
    fxpresets::save (pr);
    if (onStatus) onStatus ("SAVED AS MY PRESET \"" + juce::String (pr.name) + "\" (PRESETS... TO USE IT ANYWHERE)");
}

void MixerPage::setSlotType (int slot, FxType t)
{
    const auto& s = proc.song.mixer.slot (slot);
    browsingPlugins = false;
    if (s.type == t) { resized(); refresh(); return; }
    edit (slotOwner (slot) + " INSERT " + juce::String (insertOfSlot (slot) + 1) + " " + juce::String (fxName (t)), false,
          [slot, t] (MixerSettings& m) { initFxSlot (m.slot (slot), t); }, true);
    resized();
    refresh();
}

// ---------------------------------------------------------------------------
void MixerPage::opened()
{
    showStrips();
    grabKeyboardFocus();
}

void MixerPage::showStrips()
{
    if (integratedPages && insView != InsView::Combined) { /* (an instrument's EQ / FX page is left: the mixer's own pages) */ }
    insView = InsView::Combined;
    currentPage = Page::Strips;
    effectReturn = Page::Strips;
    updateVisibility();
    refresh();
    if (onPageShown) onPageShown();
}

ChannelEq& MixerPage::curEq()
{
    if (chInstrument >= 0) return proc.song.instruments[(size_t) chInstrument].eq;
    return proc.song.mixer.eqOfChannel (chTrack);   // (CP15 review: a track's, a group's, a return's or the master's)
}

// (item 40, CP15 review s8) the EQ page's own changes: one undo step each, named for whose EQ - an instrument's in its history, the mixer's in its
juce::String MixerPage::eqOwnerName() const
{
    if (chInstrument >= 0) return "INSTRUMENT " + juce::String::toHexString (chInstrument + 1).toUpperCase().paddedLeft ('0', 2);
    return juce::String (proc.song.mixer.eqChannelName (chTrack)).toUpperCase();
}

void MixerPage::editCurEq (const juce::String& what, std::function<void (ChannelEq&)> fn)
{
    if (chInstrument >= 0)
    {
        proc.history.instrument (chInstrument, what);
        proc.withLock ([&] { fn (proc.song.instruments[(size_t) chInstrument].eq); });
    }
    else
    {
        const int c = chTrack;
        edit (eqOwnerName() + " " + what, false, [c, fn] (MixerSettings& m) { fn (m.eqOfChannel (c)); });
    }
    eqGraph.selectFirst();
    refreshChannel();
    if (onStatus) onStatus (eqOwnerName() + " " + what);
}

std::vector<MenuItem> MixerPage::eqABMenuItems()
{
    juce::Component::SafePointer<MixerPage> safe (this);
    std::vector<MenuItem> items;
    items.push_back ({ "COPY A TO B", [safe] { if (safe) safe->editCurEq ("EQ COPY A TO B", [] (ChannelEq& q) { q.copyAToB(); }); } });
    items.push_back ({ "COPY B TO A", [safe] { if (safe) safe->editCurEq ("EQ COPY B TO A", [] (ChannelEq& q) { q.copyBToA(); }); } });
    items.push_back ({ "RESET A AND B (AND BYPASS)", [safe] { if (safe) safe->editCurEq ("EQ RESET A AND B", [] (ChannelEq& q) { q = ChannelEq {}; }); } });
    return items;
}

void MixerPage::saveEqPreset (const juce::String& name)
{
    const auto nm = name.toUpperCase().trim().substring (0, 24);
    if (nm.isEmpty()) return;
    bool had = false;
    for (const auto& p : eqpresets::all()) had = had || p.name == nm.toStdString();
    eqpresets::save (nm, curEq());
    if (onStatus) onStatus ("SAVED AS EQ PRESET " + nm + (had ? " (REPLACING THE OLD ONE)" : "") + " - IN PRESETS ON ANY EQ PAGE, IN ANY SONG");
}

std::vector<MenuItem> MixerPage::eqPresetMenuItems()
{
    juce::Component::SafePointer<MixerPage> safe (this);
    std::vector<MenuItem> items;
    items.push_back ({ "SAVE AS PRESET...", [safe]
    {
        if (! safe) return;
        auto* w = new juce::AlertWindow ("Save EQ preset", "A name for the points heard on this EQ (for any EQ page, in any song)", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", "MY EQ");
        w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result) { if (result == 1 && safe) safe->saveEqPreset (w->getTextEditorContents ("name")); }), true);
    } });
    const auto list = eqpresets::all();
    for (const auto& p : list)
    {
        const auto name = p.name;
        items.push_back ({ "LOAD " + juce::String (name), [safe, name]
        {
            if (! safe) return;
            for (const auto& q : eqpresets::all())
                if (q.name == name)
                {
                    const auto pr = q;
                    safe->editCurEq ("EQ PRESET " + juce::String (name), [pr] (ChannelEq& e) { for (int i = 0; i < kEqBands; ++i) e.band[i] = pr.band[i]; });
                    return;
                }
        } });
    }
    for (const auto& p : list)
    {
        const auto name = p.name;
        items.push_back ({ "DELETE " + juce::String (name), [safe, name] { eqpresets::remove (name); if (safe && safe->onStatus) safe->onStatus ("EQ PRESET " + juce::String (name) + " DELETED"); } });
    }
    return items;
}

// (CP15 review s7) < > on an EQ page: the next of its kind - the song's tracks round, the 8 groups round, the 2 returns, the master alone
int MixerPage::stepEqChannel (int dir) const
{
    const int nt = std::max (1, proc.song.numTracks);
    if (chTrack < kMixTracks) return (chTrack + dir + nt) % nt;
    if (chTrack < kEqChannelReturn0) return kEqChannelGroup0 + (chTrack - kEqChannelGroup0 + dir + kGroups) % kGroups;
    if (chTrack < kEqChannelMaster) return kEqChannelReturn0 + (chTrack - kEqChannelReturn0 + dir + kReturns) % kReturns;
    return kEqChannelMaster;
}

void MixerPage::openInstrument (int ins)
{
    chInstrument = juce::jlimit (0, kMaxInstruments - 1, ins);
    if (integratedPages && insView != InsView::Eq) insView = InsView::Eq;   // (POLAR: the combined page is the EQ page now)
    currentPage = Page::Channel;
    effectReturn = Page::Strips;
    updateVisibility();
    refresh();
}

bool MixerPage::showsInstrument() const { return currentPage == Page::Channel && chInstrument >= 0; }

void MixerPage::openInstrumentEq (int ins)
{
    insView = integratedPages ? InsView::Eq : InsView::Combined;
    openInstrument (ins);
}

void MixerPage::openInstrumentFx (int ins, int insert)
{
    ins = juce::jlimit (0, kMaxInstruments - 1, ins);
    if (! integratedPages) { insView = InsView::Combined; openInstrument (ins); return; }
    if (insert < 0)
    {
        insert = 0;
        for (int k = 0; k < kInstInserts; ++k) if (proc.song.mixer.inst[ins][k].type != FxType::None) { insert = k; break; }
    }
    chInstrument = ins;
    insView = InsView::Fx;
    openEffect (instrumentSlot (ins, juce::jlimit (0, kInstInserts - 1, insert)));
    effectReturn = Page::Channel;
}

bool MixerPage::eqView() const { return integratedPages && insView == InsView::Eq && currentPage == Page::Channel && chInstrument >= 0; }
// (Production Workflow item 12, owner testing corrections 22 Dec 2026, priority 4) POLAR: a track's channel page is its EQ only, as an
// instrument's EQ page - the EQ, its spectrum and hover readout, its point controls, < > between channels; the inserts, sends, fader and
// AUTO knobs stay on the strips (the AUTO knobs' CLEAR on the strip name's right-click menu)
bool MixerPage::trackEqOnly() const { return (integratedPages || chTrack >= kMixTracks) && currentPage == Page::Channel && chInstrument < 0; }   // (a group's, a return's, the master's: always)
bool MixerPage::fxView() const { return integratedPages && insView == InsView::Fx && currentPage == Page::Effect && isInstrumentSlot (fxSlot); }

void MixerPage::setSignalPathOpen (bool open) { sigOpen = open; resized(); repaint(); }

void MixerPage::setDetached (bool detach)
{
    if (proc.song.mixer.slot (fxSlot).type != FxType::Plugin || proc.pluginAt (fxSlot) == nullptr) return;
    editorArea.setDetached (fxSlot, detach);   // (DETACH: its own window, in front; ATTACH: back here - the plug-in untouched)
    updateEditorArea();
    resized(); repaint();
}

void MixerPage::updateEditorArea()
{
    const bool plug = ! browsingPlugins && proc.song.mixer.slot (fxSlot).type == FxType::Plugin, show = fxView() && plug;
    editorArea.setVisible (show);
    paramList.setVisible ((show || (plug && integratedPages && currentPage == Page::Effect)) && PluginEditorArea::floatingOnly);   // (MOD-V4 C: its parameters in the page)
    if (paramList.isVisible()) paramList.setTarget (fxSlot);
    refreshFxChrome();
    editorArea.refresh();
}

bool MixerPage::expandedNow() const
{
    return expanded && fxView() && ! browsingPlugins && proc.song.mixer.slot (fxSlot).type == FxType::Plugin;
}

void MixerPage::setEditorExpanded (bool on)
{
    if (on == expanded) return;
    expanded = on;
    updateVisibility();   // (every control shown as the page would show it, then the expanded view's fold; laid out; the editor follows)
    refresh();
}

void MixerPage::hideForExpanded()
{
    expandBtn.setToggleState (expanded, juce::dontSendNotification);
    if (! expandedNow()) return;
    for (auto* c : std::initializer_list<juce::Component*> { &effectBtn, &presetBtn, &pluginBtn, &defaultsBtn, &learnTrackBox, &learnABtn,
                                                             &learnBBtn, &modulateBtn, &instSpectrum, &editPluginBtn })
        c->setVisible (false);
    bypassBtn.setVisible (true);   // (in the DETACH row)
}

void MixerPage::refreshFxChrome()
{
    // (TB4 owner feedback, NEW-037) the three slots' names and DETACH, kept up to date as effects are loaded, replaced or
    // removed (they were only set when the page opened: a plug-in just loaded was still "1: EMPTY", with no DETACH)
    const bool fxPage = fxView();
    if (tabCount() > 0)
        for (int k = 0; k < tabCount(); ++k)
        {
            const auto& sl = proc.song.mixer.slot (tabSlot (k));
            setSlotBadge (fxTabBtn[k], fxSlotBadge (proc.song, tabSlot (k)));
            fxTabBtn[k].setButtonText ((polar() && sl.type == FxType::None ? "+ " : "") + juce::String (k + 1) + ": " + (sl.type == FxType::None ? juce::String ("EMPTY") : sl.type == FxType::Plugin ? juce::String (sl.pluginName).toUpperCase() : juce::String (fxName (sl.type))));
            fxTabBtn[k].setToggleState (tabSlot (k) == fxSlot, juce::dontSendNotification);
            fxTabBtn[k].onAccent = tabSlot (k) == fxSlot ? Theme::skin.accentSel : juce::Colours::transparentBlack;
        }
    detachBtn.setVisible (fxPage && ! browsingPlugins && proc.song.mixer.slot (fxSlot).type == FxType::Plugin);
    detachBtn.setButtonText (detachText());
    expandBtn.setVisible (detachBtn.isVisible() && ! PluginEditorArea::floatingOnly);   // (M-9: no EXPAND - the editor is never in the page)
    hideForExpanded();
}

void MixerPage::layoutFxChrome (juce::Rectangle<int>& r)
{
    // the FX page: its three slots across the top; DETACH under them on the right (a plug-in); the four MACROs and the
    // SIGNAL PATH (folded to its key, or open) along the bottom
    const float px = Theme::px;
    const int rowH = (int) (px * 11), gap = (int) std::max (2.0f, px * 1.5f);
    auto tabs = r.removeFromTop (rowH + (int) (px * 3));
    const int tw = (tabs.getWidth() - gap * 2 * (kInstInserts - 1)) / kInstInserts;
    for (int k = 0; k < kInstInserts; ++k) { fxTabBtn[k].setBounds (tabs.removeFromLeft (tw)); tabs.removeFromLeft (gap * 2); }
    r.removeFromTop (gap * 2);
    if (detachBtn.isVisible())
    {
        auto row = r.removeFromTop (rowH);
        detachBtn.setBounds (row.removeFromRight ((int) (px * 6 * (PluginEditorArea::floatingOnly ? 16 : 9) + px * 4))); row.removeFromRight (gap);   // (M-9: OPEN PLUG-IN WINDOW / ...: IN FRONT whole)
        expandBtn.setBounds (row.removeFromRight ((int) (px * 6 * 8 + px * 4)));   // (Checkpoint 13 review: in the row's free room)
        if (expandedNow()) bypassBtn.setBounds (row.removeFromLeft ((int) (px * 6 * 8 + px * 4)));   // (expanded: BYPASS up here)
        r.removeFromTop (gap * 2);
    }
    auto sig = r.removeFromBottom (sigOpen && ! dockBelow ? rowH * 2 + gap : rowH);   // (PW.6: the dock under the page - one row, the knobs have the rest)
    sigPathBtn.setBounds (sig.removeFromLeft ((int) (px * 6 * 13 + px * 4)).withHeight (rowH));
    sigPathBtn.setButtonText (juce::String::fromUTF8 (sigOpen ? "SIGNAL PATH \xe2\x96\xbe" : "SIGNAL PATH \xe2\x96\xb8"));
    sigPathArea = sigOpen ? sig.toFloat().withTrimmedLeft ((float) gap * 2) : juce::Rectangle<float>();
    r.removeFromBottom (gap * 2);
    chMacroBox = r.removeFromBottom (rowH + gap * 2).toFloat();
    {
        auto in = chMacroBox.toNearestInt();
        const int w = (in.getWidth() - gap * 3 * (kInstMacros - 1)) / kInstMacros;
        for (int k = 0; k < kInstMacros; ++k)
        {
            auto cell = in.removeFromLeft (w).withSizeKeepingCentre (w, rowH); in.removeFromLeft (gap * 3);
            macroBtn[k]->setBounds (cell.removeFromLeft (std::min (cell.getWidth() * 2 / 5, (int) (px * 6 * 9 + px * 4)))); cell.removeFromLeft (gap);
            macroBar[k]->setBounds (cell);   // (its name, MACRO n, and value on the bar where they fit)
        }
    }
    r.removeFromBottom (gap * 2);
}

void MixerPage::paintSignalPath (juce::Graphics& g)
{
    // the instrument's sound in order, one key each: lit when that stage does something
    if (sigPathArea.isEmpty() || chInstrument < 0) return;
    namespace M = modern;
    const auto& T = M::live();
    const auto& in = proc.song.instruments[(size_t) chInstrument];
    struct Stage { juce::String name; bool on; };
    std::vector<Stage> st { { in.isPlugin() ? "PLUG-IN" : "SAMPLE", true }, { "FILTER", in.volEnv.on || in.filter != FilterType::Off },
                            { "UTILITY", in.hasUtility() }, { "EQ", in.hasEq() } };
    for (int k = 0; k < kInstInserts; ++k) { const auto& sl = proc.song.mixer.inst[chInstrument][k]; st.push_back ({ "FX " + juce::String (k + 1), sl.active() }); }
    st.push_back ({ "MIXER", true });
    if (T.polar())
    {
        namespace P = M::polar; const float aw = T.s (18), kw = (sigPathArea.getWidth() - aw * (float) (st.size() - 1)) / (float) st.size(); auto a = sigPathArea;
        for (size_t i = 0; i < st.size(); ++i)
        {
            M::State ks; P::key (g, a.removeFromLeft (kw), T, st[i].name, st[i].on, M::KeyKind::Normal, ks, P::css (12));
            if (i + 1 < st.size()) M::paint::text (g, juce::String::fromUTF8 ("\xe2\x96\xb8"), a.removeFromLeft (aw), T.label (P::css (12)), P::col::soft, juce::Justification::centred);
        }
        return;
    }
    const float px = Theme::px, arrowW = px * 8;
    const float w = (sigPathArea.getWidth() - arrowW * (float) (st.size() - 1)) / (float) st.size();
    auto r = sigPathArea.withSizeKeepingCentre (sigPathArea.getWidth(), std::min (sigPathArea.getHeight(), px * 11));
    // (the words as big as fit every key: the longest one decides)
    float fh = std::min (r.getHeight() * 0.56f, px * 6.5f);
    for (const auto& x : st)
        while (fh > px * 3.0f && juce::GlyphArrangement::getStringWidth (T.mono (fh), x.name) > w - px * 2) fh -= px * 0.25f;
    const auto f = T.mono (fh);
    for (size_t i = 0; i < st.size(); ++i)
    {
        auto key = r.removeFromLeft (w);
        g.setColour (st[i].on ? T.accent.withAlpha (0.20f) : juce::Colours::transparentBlack); g.fillRoundedRectangle (key, px);
        g.setColour (st[i].on ? T.accent : T.muted); g.drawRoundedRectangle (key.reduced (0.5f), px, std::max (1.0f, px * 0.4f));
        M::paint::text (g, st[i].name, key, f, st[i].on ? T.text : T.muted, juce::Justification::centred);
        if (i + 1 < st.size()) M::paint::text (g, juce::String::fromUTF8 ("\xe2\x86\x92"), r.removeFromLeft (arrowW), f, T.muted, juce::Justification::centred);
    }
}

bool MixerPage::showsInstrumentPage() const
{
    return showsInstrument() || (currentPage == Page::Effect && isInstrumentSlot (fxSlot));
}

void MixerPage::followInstrument (int ins)
{
    ins = juce::jlimit (0, kMaxInstruments - 1, ins);
    if (showsInstrument()) { if (chInstrument != ins) openInstrument (ins); }
    else if (currentPage == Page::Effect && isInstrumentSlot (fxSlot) && instrumentOfSlot (fxSlot) != ins)
    {
        chInstrument = ins;   // (BACK / Esc from the insert: this instrument's EQ / FX page)
        openEffect (instrumentSlot (ins, insertOfSlot (fxSlot)));
    }
}

void MixerPage::setIntegratedInstrumentPages (bool on)
{
    // (called by the window's layout: no callback from here, the window is laying out already)
    if (integratedPages == on) return;
    integratedPages = on;
    showHeaderKeys();
    resized();
    repaint();
}

void MixerPage::showHeaderKeys()
{
    const bool inset = insetInWindow();
    closeBtn.setVisible (! inset);
    backBtn.setVisible (currentPage != Page::Strips && ! inset);
}

void MixerPage::selectTrack (int track)
{
    if (track < 0 || track >= proc.song.numTracks) return;
    proc.editorState.track = track;
    if (onStatus) onStatus ("TRACK " + juce::String (track + 1) + (proc.song.trackNames[(size_t) track].empty() ? juce::String() : " (" + juce::String (proc.song.trackNames[(size_t) track]).toUpperCase() + ")")
                            + " PICKED - DOUBLE-CLICK ITS NAME TO TYPE ONE; EQ OPENS ITS CHANNEL");
    refresh();
}

void MixerPage::openChannel (int track)
{
    chInstrument = -1;
    insView = InsView::Combined;
    // (CP15 review s7) a track's channel, or a group's, a return's or the master's EQ page (kEqChannelGroup0 ...)
    chTrack = track >= kMixTracks ? juce::jlimit (kMixTracks, kEqChannels - 1, track) : juce::jlimit (0, std::max (0, proc.song.numTracks - 1), track);
    currentPage = Page::Channel;
    updateVisibility();
    refresh();
}

// the mixer's own slots in order (the song's tracks, the sends, the master), stepped through by < >
int MixerPage::stepMixerSlot (int slot, int dir) const
{
    std::vector<int> order;
    for (int t = 0; t < proc.song.numTracks; ++t) for (int k = 0; k < kChannelInserts; ++k) order.push_back (trackSlot (t, k));
    // (mixer stage 6) the groups' in a song that uses groups (or has an effect on one)
    for (int g = 0; g < kGroups; ++g)
        if (proc.song.mixer.routingUsed() || proc.song.mixer.group[g].anyInsert())
            for (int k = 0; k < kChannelInserts; ++k) order.push_back (groupSlot (g, k));
    for (int r = 0; r < kReturns; ++r) for (int k = 0; k < kChannelInserts; ++k) order.push_back (returnSlot (r, k));
    for (int k = 0; k < kChannelInserts; ++k) order.push_back (masterSlot (k));
    const auto it = std::find (order.begin(), order.end(), slot);
    const int i = it == order.end() ? 0 : (int) (it - order.begin());
    const int n = (int) order.size();
    return order[(size_t) (((i + dir) % n + n) % n)];
}

std::vector<PixButton*> MixerPage::stripInsertKeys (int strip)
{
    std::vector<PixButton*> out;
    if (strip < 0 || strip >= (int) strips.size()) return out;
    for (auto& b : strips[(size_t) strip]->slotBtn) out.push_back (&b);
    return out;
}
float MixerPage::stripFaderTravel (int strip) const { return strip >= 0 && strip < (int) strips.size() ? strips[(size_t) strip]->fader.travelPx() : 0.0f; }
float MixerPage::stripMeterHeight (int strip) const { return strip >= 0 && strip < (int) strips.size() ? strips[(size_t) strip]->fader.meterPx() : 0.0f; }
int MixerPage::stripRowHeight (int strip) const { return strip >= 0 && strip < (int) strips.size() ? strips[(size_t) strip]->rowHeight : 0; }
PixButton* MixerPage::stripMoreKey (int strip) { return strip >= 0 && strip < (int) strips.size() ? &strips[(size_t) strip]->moreBtn : nullptr; }

void MixerPage::setInsertsOpen (bool open)
{
    insOpen = open;
    for (auto& st : strips) { st->resized(); st->refresh(); }
}

int MixerPage::songModulatorEffect (int mod) const
{
    if (mod < 0 || mod >= kMods) return -1;
    const auto& md = proc.song.mixer.mods.mod[mod];
    if (! md.on()) return -1;
    for (const auto& r : md.route)
    {
        if (! r.valid() || r.target < 0 || r.target >= kTotalSlots) continue;
        const auto& s = proc.song.mixer.slot (r.target);
        if (s.type == FxType::None || s.type == FxType::Plugin || ! fxid::ofCurrent (proc.song.mixer, r.target, r.fxId)) continue;
        if (isTrackSlot (r.target) && trackOfSlot (r.target) >= proc.song.numTracks) continue;
        return r.target;
    }
    return -1;
}

void MixerPage::showSectionOnDemand (int slot)
{
    openEffect (slot);
    sectionOnDemand = true; sectionSlot = fxSlot;
    refresh();
    if (onInstrumentPageChanged) onInstrumentPageChanged();   // (the section takes the dock's place: the window lays out again)
}

bool MixerPage::openSongModulatorSection (int mod)
{
    const int slot = songModulatorEffect (mod);
    if (slot < 0) return false;
    showSectionOnDemand (slot);
    // its own tab when it is one of the effect's tab modulators; else MORE shows it (item 33's way)
    bool onTab = false;
    for (auto t : devMods->tabs()) if (deviceModulator (proc.song.mixer.mods, slot, t) == mod) { devMods->selectTab (t); onTab = true; break; }
    if (! onTab) devMods->showOther (mod);
    refresh();
    if (onStatus) onStatus ("MOD " + juce::String (mod + 1) + ": ALL ITS SETTINGS ON " + slotOwner (slot) + " INSERT " + juce::String (insertOfSlot (slot) + 1) + " - LEAVE THE PAGE TO FOLD THE SECTION AGAIN");
    return devMods->isVisible() && devMods->modulator() == mod;
}

void MixerPage::openEffect (int slot)
{
    pickingEffect = false; fxTiles.setVisible (false);
    if (juce::jlimit (0, kTotalSlots - 1, slot) != fxSlot) fxModsExpanded = false;   // (item 1: another effect opens with its knobs)
    fxSlot = juce::jlimit (0, kTotalSlots - 1, slot);
    browsingPlugins = false;
    // LEARN is for the slot's own track, or the pattern's current track for returns / the master
    learnTrackBox.setValue ((isTrackSlot (fxSlot) ? trackOfSlot (fxSlot) : proc.editorState.track) + 1);
    // skip the inserts of tracks the song doesn't have (to the first send's)
    if (isTrackSlot (fxSlot) && trackOfSlot (fxSlot) >= proc.song.numTracks) fxSlot = returnSlot (0, 0);
    effectReturn = currentPage == Page::Channel ? Page::Channel : (currentPage == Page::Effect ? effectReturn : Page::Strips);
    if (! isInstrumentSlot (fxSlot)) insView = InsView::Combined;   // (a mixer track's or a send's effect: the mixer's own page)
    currentPage = Page::Effect;
    updateVisibility();
    refresh();
    if (onPageShown) onPageShown();
}

void MixerPage::updateVisibility()
{
    const bool strip = currentPage == Page::Strips, ch = currentPage == Page::Channel, fx = currentPage == Page::Effect, mods = currentPage == Page::Mods;
    deck->setVisible (strip);
    if (! strip && slotChooser != nullptr) slotChooser->close();
    resetAllBtn.setVisible (strip);
    modsBtn.setVisible (strip);
    groupsBtn.setVisible (strip && onOpenGroups != nullptr);
    duckBtn.setVisible (strip);
    lowEndBtn.setVisible (strip);
    meterBtn.setVisible (strip);
    fullBtn.setVisible (strip);
    fadersBtn.setVisible (strip);
    {
        const bool pl = strip && polar(); const bool gv = stripPage == kGroupsView; const int w = stripWidthNow(), nt0 = std::max (1, proc.song.numTracks);
        for (int k = 0; k < 3; ++k) { widthKey[k].setVisible (pl && (k < 2 || (! gv && nt0 > 8))); widthKey[k].setToggleState (k == w || (gv && k == std::min (w, 1)), juce::dontSendNotification); }
        widthKey[2].setButtonText ("ALL " + juce::String (nt0));
        for (auto* b : { &bankPrev, &bankNext, &compactBtn, &pickEq, &pickFx, &pickMod }) b->setVisible (pl);
        const int banks = gv ? (w == 0 ? 2 : 1) : w == 2 ? 1 : w == 0 ? (nt0 + 3) / 4 : (nt0 + 7) / 8, at = gv ? (w == 0 ? groupBank4 : 0) : w == 2 ? 0 : w == 0 ? stripBank4 : stripPage;
        bankPrev.setEnabled (at > 0); bankNext.setEnabled (at < banks - 1);
        if (pl)
        {
            modsBtn.setVisible (false); groupsBtn.setVisible (false);
            compactBtn.setToggleState (! stripFaders && stripCompact, juce::dontSendNotification); fullBtn.setToggleState (! stripFaders && ! stripCompact, juce::dontSendNotification); fadersBtn.setToggleState (stripFaders, juce::dontSendNotification);
        }
    }
    for (int t = 0; t < kMixTracks; ++t)
    {
        duckFromBtn[t]->setVisible (strip && duckOn && t < proc.song.numTracks);
        duckToBtn[t]->setVisible (strip && duckOn && t < proc.song.numTracks);
    }
    for (auto* c : std::initializer_list<juce::Component*> { &duckDepth, &duckRelease, &duckOthersBtn, &duckClearBtn, &duckLineUpBtn }) c->setVisible (strip && duckOn);
    for (int g = 0; g < kGroups; ++g) duckGroupBtn[g]->setVisible (strip && duckOn);
    modPage->setVisible (mods);
    modulateBtn.setVisible (false);
    showHeaderKeys();   // CLOSE; BACK off the strips (neither on an instrument's own page in the page area: PG-021)
    const bool insPage = ch && chInstrument >= 0;   // (an instrument's own EQ / FX: no sends, fader or knobs)
    prevBtn.setVisible (! strip && ! insPage && ! mods);
    nextBtn.setVisible (! strip && ! insPage && ! mods);
    const int nt = proc.song.numTracks;
    const bool tabs = polarStripTabs();
    if (! tabs && stripPage > 1) stripPage = 0;   // (MF-002: ALL is POLAR's; another skin starts at 1-8 - and has the GROUPS page, not the view)
    if (nt <= 8 && stripPage != kGroupsView) stripPage = 0;
    groupsBtn.setToggleState (stripPage == kGroupsView, juce::dontSendNotification);
    stripPageBtn.setVisible (strip && nt > 8 && ! tabs);
    stripPageBtn.setButtonText (stripPage == 0 ? "TRACKS 9-" + juce::String (nt) + " " + juce::String::charToString ((juce::juce_wchar) 1)
                                               : juce::String::charToString ((juce::juce_wchar) 8) + " TRACKS 1-8");
    for (int v = 0; v < 3; ++v)
    {
        stripTab[v].setVisible (strip && nt > 8 && tabs && ! polar());   // (PW.7: 4 WIDE / 8 CHANNELS / ALL 16 and < > in their place)
        stripTab[v].setToggleState (stripPage == v, juce::dontSendNotification);   // (none lit on the GROUPS view)
    }
    stripTab[1].setButtonText ("9-" + juce::String (nt));
    stripTab[2].setButtonText ("ALL " + juce::String (nt));
    for (int i = 0; i < (int) strips.size(); ++i)
        strips[(size_t) i]->setVisible (strip && (i < kMixTracks ? stripShown (i) && stripPage != kGroupsView
                                                  : i >= kFirstGroupStrip ? stripPage == kGroupsView && (! polar() || stripWidthNow() != 0 || (i - kFirstGroupStrip) / 4 == groupBank4) : true));
    eqGraph.setVisible (ch);
    if (! fx) { instSpectrum.setVisible (false); instSpectrum.setInstrument (-1); }
    for (auto* c : std::initializer_list<juce::Component*> { &ptType, &ptOn, &ptRemove, &eqSpecBtn, &ptFreq, &ptGain, &ptQ, &eqFlatBtn,
                                                             &eqBypassBtn, &eqABtn, &eqBBtn, &eqABMenuBtn, &eqPresetBtn })
        c->setVisible (ch);
    for (auto& d : eqDial) d.setVisible (ch && polar() && eqOnlyPage());
    if (ch && polar() && eqOnlyPage()) for (auto* b : { &ptFreq, &ptGain, &ptQ }) b->setVisible (false);
    for (int k = 0; k < kChannelInserts; ++k) chInsert[k].setVisible (ch && ! eqOnlyPage() && (chInstrument < 0 || k < kInstInserts));   // (an instrument has 4)
    const bool eqOnly = trackEqOnly();   // (item 12)
    for (auto& s : chSend) s.setVisible (ch && ! insPage && ! eqOnly);
    for (auto& b : chPre) b.setVisible (ch && ! insPage && ! eqOnly);
    chFader.setVisible (ch && ! insPage && ! eqOnly);
    chClearA.setVisible (ch && ! insPage && ! eqOnly); chClearB.setVisible (ch && ! insPage && ! eqOnly);
    const bool fxPage = fxView();
    if (fxPage) chInstrument = instrumentOfSlot (fxSlot);   // (the MACROs are this instrument's)
    for (int k = 0; k < kInstMacros; ++k) { macroBar[k]->setVisible ((insPage && ! eqView()) || fxPage); macroBtn[k]->setVisible ((insPage && ! eqView()) || fxPage); }
    for (int k = 0; k < kChannelInserts; ++k) fxTabBtn[k].setVisible (k < tabCount());
    sigPathBtn.setVisible (fxPage);
    refreshFxChrome();
    learner.cancel();
    effectBtn.setVisible (fx && ! polar()); presetBtn.setVisible (fx);
    for (auto* c : std::initializer_list<juce::Component*> { &pluginBtn, &rescanBtn, &editPluginBtn, &listCloseBtn, &pluginList,
                                                             &learnTrackBox, &learnABtn, &learnBBtn })
        c->setVisible (false);   // (the effect page shows the ones it needs)
    bypassBtn.setVisible (fx);
    defaultsBtn.setVisible (fx);
    for (int i = 0; i < kFxParams; ++i) { param[i]->setVisible (false); paramToggle[i]->setVisible (false); }
    devMods->setVisible (false);   // (WP8: refreshEffect shows it on a built-in effect's page)
    lfoShape->setVisible (false);  // (NEW-055: so is MF-001's LFO SHAPE selector - it stayed on the EQ page after a MORPH FILTER)
    fxBackBtn.setVisible (false);  // (item 1, option B: shown again by layoutModsExpanded when the section has the whole FX page)
    resized();
    updateEditorArea();
    repaint();
    // (PG-021) the window lays out again when an instrument's own page comes up or goes (beside the panels or not)
    // (M-5) and between the EQ-only page (the panels beside it) and an effect's (the dock under it)
    if (const bool insPage = showsInstrumentPage(), eqOnly = eqOnlyPage(); insPage != lastInstrumentPage || eqOnly != lastEqOnlyPage)
    {
        lastInstrumentPage = insPage;
        lastEqOnlyPage = eqOnly;
        if (onInstrumentPageChanged) onInstrumentPageChanged();
    }
}

void MixerPage::refresh()
{
    // the track count may have changed
    const int nt = proc.song.numTracks;
    if (currentPage == Page::Strips)
        for (int i = 0; i < kMixTracks; ++i)
            if (strips[(size_t) i]->isVisible() != stripShown (i)) { updateVisibility(); break; }
    if (currentPage == Page::Channel && chTrack < kMixTracks && chTrack >= nt) chTrack = 0;

    for (auto& s : strips) if (s->isVisible()) s->refresh();
    if (slotChooser != nullptr) slotChooser->refresh();
    if (currentPage == Page::Strips && duckOn)
    {
        for (int t = 0; t < kMixTracks; ++t)
            if (duckFromBtn[t]->isVisible() != (t < nt)) { updateVisibility(); break; }
        refreshDuck();
    }
    if (currentPage == Page::Channel) refreshChannel();
    if (currentPage == Page::Effect) refreshEffect();
    if (currentPage == Page::Mods) modPage->refresh();
    repaint();
}

void MixerPage::refreshPoint()
{
    const auto& q = curEq();
    const int b = eqGraph.selected;
    const bool has = b >= 0 && b < kEqBands && q.band[b].used;
    const EqBand e = has ? q.band[b] : EqBand {};
    ptType.setButtonText (has ? juce::String (eqTypeName (e.type)) : juce::String ("NO POINT"));
    ptOn.setToggleState (has && e.on, juce::dontSendNotification);
    ptFreq.setValue (mixmap::freqToSlider (e.freq));
    ptGain.setValue (mixmap::gainToSlider (e.gain));
    ptQ.setValue (mixmap::qToSlider (e.q));
    for (auto* c : std::initializer_list<juce::Component*> { &ptType, &ptOn, &ptRemove, &ptFreq }) c->setEnabled (has);
    ptGain.setEnabled (has && e.hasGain());
    ptQ.setEnabled (has && e.hasQ());
    for (int c = 0; c < 3; ++c)
    {
        auto& d = eqDial[c]; const auto* bar = c == 0 ? &ptFreq : c == 1 ? &ptGain : &ptQ;
        d.setValue (bar->value); d.setEnabled (bar->isEnabled()); d.setAlpha (bar->isEnabled() && e.on ? 1.0f : 0.45f);
    }
    ptGain.showFill = has && e.hasGain();
    ptQ.showFill = has && e.hasQ();
    for (auto* c : std::initializer_list<juce::Component*> { &ptFreq, &ptGain, &ptQ }) c->setAlpha (c->isEnabled() && e.on ? 1.0f : 0.45f);
    eqFlatBtn.setEnabled (q.points() > 0);
    eqBypassBtn.setToggleState (q.bypass, juce::dontSendNotification);
    eqABtn.setToggleState (! q.onB, juce::dontSendNotification);
    eqBBtn.setToggleState (q.onB, juce::dontSendNotification);
    eqGraph.repaint();
    repaint (bandBox.toNearestInt());
}

void MixerPage::refreshChannel()
{
    const auto& c = proc.song.mixer.ch[std::min (chTrack, kMixTracks - 1)];
    if (chInstrument >= 0) { if (eqGraph.instrument != chInstrument) eqGraph.setInstrument (chInstrument); }
    else if (eqGraph.track != chTrack || eqGraph.instrument >= 0) eqGraph.setTrack (chTrack);
    if (eqGraph.selected >= 0 && ! curEq().band[eqGraph.selected].used) eqGraph.selectFirst();
    refreshPoint();
    for (int k = 0; k < kChannelInserts; ++k)
    {
        if (chInstrument >= 0 && k >= kInstInserts) { chInsert[k].setVisible (false); continue; }   // (an instrument has 4)
        const auto& s = chInstrument >= 0 ? proc.song.mixer.inst[chInstrument][k] : c.inserts[k];
        setSlotBadge (chInsert[k], fxSlotBadge (proc.song, chInstrument >= 0 ? instrumentSlot (chInstrument, k) : trackSlot (std::min (chTrack, kMixTracks - 1), k)));   // (stage 6: A / M)
        chInsert[k].setButtonText (juce::String (k + 1) + ": " + (s.type == FxType::None ? juce::String ("EMPTY")
                                   : s.type == FxType::Plugin ? juce::String (s.pluginName) : juce::String (fxName (s.type)))
                                   + (s.type != FxType::None && s.bypass ? " (OFF)" : ""));
        chInsert[k].setToggleState (s.active(), juce::dontSendNotification);
    }
    for (int s = 0; s < kSends; ++s)
    {
        chSend[s].setValue (c.send[s]);
        chPre[s].setToggleState (c.sendPre[s], juce::dontSendNotification);
    }
    chFader.setValue (FaderMeter::dbToPos (c.volumeDb));
    if (chInstrument >= 0)
        for (int k = 0; k < kInstMacros; ++k)
        {
            const auto& im = proc.song.mixer.instMacro[chInstrument][k];
            macroBar[k]->setValue (im.value);
            macroBtn[k]->setButtonText (im.routes() > 0 ? juce::String (im.routes()) + " TARGET" + (im.routes() == 1 ? "" : "S") : juce::String ("TARGETS..."));
        }
    eqGraph.repaint();
}

GateStepEditor& MixerPage::gateStepEditor() { return devMods->gateEditor(); }

bool MixerPage::polarDevice() const
{
    if (currentPage != Page::Effect || browsingPlugins || fxSlot < 0 || fxSlot >= kTotalSlots) return false;
    if (! (modern::appliesTo (*this) && modern::live().polar())) return false;
    return isBuiltinFx (proc.song.mixer.slot (fxSlot).type);
}

bool MixerPage::polarMorph() const
{
    return polarDevice() && proc.song.mixer.slot (fxSlot).type == FxType::Morph;
}

void MixerPage::refreshEffect()
{
    const auto& s = proc.song.mixer.slot (fxSlot);
    effectBtn.setButtonText ("EFFECT: " + (s.type == FxType::Plugin ? juce::String (s.pluginName).toUpperCase().substring (0, 18) : juce::String (fxName (s.type))));
    presetBtn.setEnabled (isBuiltinFx (s.type) && ! browsingPlugins);
    const bool isPlugin = s.type == FxType::Plugin;
    const bool fx = currentPage == Page::Effect;
    pluginBtn.setToggleState (isPlugin || browsingPlugins, juce::dontSendNotification);
    pluginBtn.setVisible (fx && ! polar());
    const bool learnable = fx && ! browsingPlugins && s.type != FxType::None;
    learnTrackBox.setVisible (learnable); learnABtn.setVisible (learnable); learnBBtn.setVisible (learnable);
    modulateBtn.setVisible (learnable);
    modulateBtn.setToggleState (learner.armed && learner.what == 2, juce::dontSendNotification);
    learnABtn.setToggleState (learner.armed && learner.what == 0, juce::dontSendNotification);
    learnBBtn.setToggleState (learner.armed && learner.what == 1, juce::dontSendNotification);
    if (! fx || ! polar()) pickingEffect = false;
    fxTiles.setVisible (pickingEffect);
    pickCancelBtn.setVisible (fx && polar() && (pickingEffect || browsingPlugins));
    for (auto& b : fxKind) b.setVisible (fx && polar() && (pickingEffect || browsingPlugins));
    pluginList.setVisible (fx && browsingPlugins);
    pluginSearch.setVisible (fx && browsingPlugins);
    instSpectrum.setVisible (fx && ! browsingPlugins && isInstrumentSlot (fxSlot) && (polar() ? isBuiltinFx (s.type) : ! dockBelow));
    if (! instSpectrum.isVisible()) instSpectrum.setInstrument (-1);
    rescanBtn.setVisible (fx && browsingPlugins);
    listCloseBtn.setVisible (fx && browsingPlugins);
    editPluginBtn.setVisible (fx && isPlugin && ! browsingPlugins);
    editPluginBtn.setEnabled (proc.pluginLoaded (fxSlot));
    bypassBtn.setToggleState (s.bypass, juce::dontSendNotification);
    bypassBtn.setEnabled (s.type != FxType::None);
    defaultsBtn.setEnabled (s.type != FxType::None);
    const auto& ps = fxParams (s.type);
    bool layoutChanged = false;
    for (int i = 0; i < kFxParams; ++i)
    {
        const bool has = i < (int) ps.size() && ! ps[(size_t) i].hidden && currentPage == Page::Effect && ! browsingPlugins   // (Test Build 6: a hidden one has its own editor)
                         && ! (i == kMorphLfoShape && polarMorph());   // (MF-001: POLAR's MORPH shows its LFO SHAPE as the selector)
        const bool tog = has && ps[(size_t) i].toggle;
        if (param[i]->isVisible() != (has && ! tog) || paramToggle[i]->isVisible() != tog) layoutChanged = true;
        param[i]->setVisible (has && ! tog);
        paramToggle[i]->setVisible (tog);
        if (! has) continue;
        if (tog)
        {
            paramToggle[i]->setButtonText (juce::String (ps[(size_t) i].name) + ": " + (s.p[i] > 0.5f ? "ON" : "OFF"));
            setTip (paramToggle[i].get(), juce::String (ps[(size_t) i].name) + "  -  " + juce::String (fxName (s.type)) + "\nClick: on / off");
            paramToggle[i]->setToggleState (s.p[i] > 0.5f, juce::dontSendNotification);
        }
        else
        {
            param[i]->setLabel (ps[(size_t) i].name);
            param[i]->defaultValue = ps[(size_t) i].def;
            setTip (param[i].get(), juce::String (ps[(size_t) i].name) + "  -  " + juce::String (fxName (s.type)) + movedByText (fxSlot, i)
                    + "\nDrag or scroll to change, SHIFT for fine.  Double-click: default.\nRight-click: automate it, or a modulator to move it");
            param[i]->setValue (s.type == FxType::Morph && i == kMorphLfoShape && ! proc.song.mixer.morphShapeOn ? 0.0f : s.p[i]);   // (MF-001: inert: SINE)
            param[i]->repaint();
        }
        param[i]->setAlpha (s.bypass ? 0.5f : 1.0f);
        paramToggle[i]->setAlpha (s.bypass ? 0.5f : 1.0f);
    }
    {
        // (Mac feedback MF-001) POLAR's MORPH FILTER: the LFO SHAPE selector shows the slot's control
        const bool sel = polarMorph();
        if (lfoShape->isVisible() != sel) layoutChanged = true;
        lfoShape->setVisible (sel);
        // (a song that hasn't switched LFO SHAPEs on plays SINE, whatever an older song's twelfth place holds: the selector says so)
        if (sel) { lfoShape->setShape (proc.song.mixer.morphShapeOn ? fxChoice (s.p[kMorphLfoShape], kMorphLfoShapes) : 0); lfoShape->setDimmed (s.bypass); }
    }
    {
        // (Test Build 6, WP8) a built-in effect under POLAR: its modulation section (tabs it supports) and the GATE's steps
        const bool dev = polarDevice();
        // (M-5) the section opened from SONG MODULATORS stays open on that effect's page only: another page or effect folds it again
        if (sectionOnDemand && (currentPage != Page::Effect || fxSlot != sectionSlot || ! dev)) { sectionOnDemand = false; sectionFolded = true; }
        devMods->setOpenOnDemand (sectionOnDemand);
        if (dev) devMods->setSlot (fxSlot);
        // (M-5, owner 24 Dec 2026) the V4 interface by default: the section is folded away - the bank's dock and right-click MAP MODULATION
        // take its place, the song's 32 modulators stay on the MODULATION page (SONG MODULATORS); a TREMOLO's GATE steps are the effect's
        // own, so its section still shows for them
        const bool showMods = dev && (modV4Default() && ! sectionOnDemand ? devMods->gateTabShown() : ! devMods->tabs().empty());
        if (devMods->isVisible() != showMods) layoutChanged = true;
        devMods->setVisible (showMods);
    }
    if (layoutChanged) resized();
    if (expandedNow()) { hideForExpanded(); resized(); }   // (Checkpoint 13 review: the expanded view's fold, laid out)
    if (sectionFolded) { sectionFolded = false; if (onInstrumentPageChanged) onInstrumentPageChanged(); }   // (M-5: the dock comes back - the window lays out again)
    updateEditorArea();   // (NEW-037: a plug-in just loaded, replaced or picked: its editor at once)
    repaint();
}

// ---------------------------------------------------------------- plug-ins
void MixerPage::showPluginList (bool show)
{
    browsingPlugins = show;
    if (show) { pickingEffect = false; fxTiles.setVisible (false); }
    for (int k = 0; k < 2; ++k) { fxKind[k].setVisible (show && polar()); fxKind[k].setToggleState (k == 1, juce::dontSendNotification); }
    if (show)
    {
        refreshPluginList();
        // first time: look for plug-ins
        if (pluginChoices.empty() && ! proc.pluginHost.isScanning()) proc.pluginHost.startScan();
    }
    resized();
    refreshEffect();
    if (onPageShown) onPageShown();
}

void MixerPage::refreshPluginList (bool keepPlace, const std::string& toggledKey)
{
    const auto& s = proc.song.mixer.slot (fxSlot);
    const std::string was = pluginList.selected >= 0 && pluginList.selected < (int) pluginChoices.size() ? prv::PluginHost::keyFor (pluginChoices[(size_t) pluginList.selected]) : s.pluginKey;
    // (item 35) a favourite added or taken away: the list stays where it was (as SynthPage::refreshList)
    // (anchored on the first plug-in shown that isn't the one starred - that one moves - so the screen keeps what it showed)
    const int top = pluginList.scrollTop();
    std::string topKey; int topOff = 0;
    if (keepPlace)
        for (int i = std::max (0, top); i < (int) pluginChoices.size(); ++i)
            if (const auto k = prv::PluginHost::keyFor (pluginChoices[(size_t) i]); k != toggledKey) { topKey = k; topOff = i - top; break; }
    const auto all = proc.pluginHost.effects();
    listedPluginTotal = (int) all.size();
    pluginChoices = pluginSearch.filter (all);
    pluginList.selected = 0;
    for (int i = 0; i < (int) pluginChoices.size(); ++i)
        if (prv::PluginHost::keyFor (pluginChoices[(size_t) i]) == was) pluginList.selected = i;
    if (keepPlace)
    {
        int newTop = std::min (top, std::max (0, (int) pluginChoices.size() - 1));
        for (int i = 0; i < (int) pluginChoices.size(); ++i)
            if (prv::PluginHost::keyFor (pluginChoices[(size_t) i]) == topKey) newTop = i - topOff;
        pluginList.setScrollTop (newTop);
    }
    else pluginList.ensureVisible (pluginList.selected);
    pluginList.repaint();
    repaint();
}

void MixerPage::choosePlugin (int row)
{
    if (row < 0 || row >= (int) pluginChoices.size()) return;
    const auto d = pluginChoices[(size_t) row];
    const std::string key = prv::PluginHost::keyFor (d);
    const std::string name = d.name.toUpperCase().toStdString();
    browsingPlugins = false;
    edit (slotOwner (fxSlot) + " INSERT " + juce::String (insertOfSlot (fxSlot) + 1) + " " + juce::String (name), false,
          [this, key, name] (MixerSettings& m)
          {
              auto& sl = m.slot (fxSlot);
              sl = FxSlot {};
              sl.type = FxType::Plugin;
              sl.pluginKey = key;
              sl.pluginName = name;
          }, true);
    resized();
    refreshEffect();
    if (onStatus)
    {
        if (proc.pluginLoaded (fxSlot)) onStatus (juce::String (name) + (! fxView() ? " LOADED - OPEN PLUG-IN WINDOW TO EDIT IT"
                                                              : PluginEditorArea::floatingOnly ? " LOADED - ITS EDITOR IS IN ITS OWN WINDOW; ITS PARAMETERS ARE HERE (RIGHT-CLICK: MAP MODULATION / AUTOMATE)"
                                                                                               : " LOADED - ITS EDITOR IS ON THIS PAGE (DETACH: ITS OWN WINDOW)"));
        else onStatus (juce::String (name) + ": " + proc.pluginHost.lastError (key));
    }
}

// (Production Workflow D8, item 33) an effect knob's right-click: a modulation source - a new LFO / ENV / STEPPER on this effect's
// modulation section (its first free tab of that kind), or a modulator already in the song moving it too; one moving it can stop
// (item 33, owner testing corrections 22 Dec 2026, priority 5) which modulators move a control - in its tooltip, so it can be read
// where it is turned: "MOVED BY MOD 1 (LFO, ITS LFO 1 TAB) +40%"
// (item 33, CP15 review s9) where a modulator moving an effect is edited in the effect's own section: its tab (0 .. 5), MORE (-2: no tab shows
// it - the overflow tab does), or -1: the effect has no modulation section (the MODULATION page)
int MixerPage::sectionPlaceOf (int slot, int m) const
{
    if (slot < 0 || slot >= kTotalSlots) return -1;
    const auto tabs = deviceTabs (proc.song.mixer.slot (slot), slot);
    if (tabs.empty()) return -1;
    for (auto t : tabs) if (deviceModulator (proc.song.mixer.mods, slot, t) == m) return (int) t;
    return -2;
}

juce::String MixerPage::movedByText (int slot, int param) const
{
    juce::String t;
    const auto& mods = proc.song.mixer.mods;
    for (int m = 0; m < kMods; ++m)
    {
        const auto& md = mods.mod[m];
        if (! md.on()) continue;
        for (const auto& r : md.route)
        {
            if (! r.valid() || r.target != slot || r.param != param) continue;
            const int place = sectionPlaceOf (slot, m);
            const juce::String tab = place >= 0 ? ", ITS " + juce::String (deviceTabName ((DeviceTab) place)) + " TAB" : place == -2 ? juce::String (", ITS MORE TAB") : juce::String (", THE MODULATION PAGE");
            t << (t.isEmpty() ? "\nMOVED BY " : ", ") << "MOD " << (m + 1) << " (" << modSourceName (md.source) << tab << ") "
              << (r.amount >= 0 ? "+" : "") << juce::roundToInt (r.amount * 100.0f) << "%";
        }
    }
    return t;
}

std::vector<MenuItem> MixerPage::modulationItems (int slot, int param)
{
    std::vector<MenuItem> items;
    if (slot < 0 || slot >= kTotalSlots || devMods == nullptr) return items;
    const auto& mods = proc.song.mixer.mods;
    const auto& sl = proc.song.mixer.slot (slot);
    juce::Component::SafePointer<MixerPage> safe (this);
    const bool free = mods.firstFree() >= 0;
    const bool section = devMods->isVisible() && devMods->slot() == slot;   // (M-5: folded away, the section's tabs aren't offered)
    for (auto pair : { std::pair<DeviceTab, DeviceTab> { DeviceTab::Lfo1, DeviceTab::Lfo2 }, std::pair<DeviceTab, DeviceTab> { DeviceTab::Env1, DeviceTab::Env2 },
                       std::pair<DeviceTab, DeviceTab> { DeviceTab::Step, DeviceTab::Step } })
    {
        if (! section && modV4Default()) break;
        DeviceTab tab = pair.first;
        if (deviceModulator (mods, slot, tab) >= 0) tab = pair.second;
        if (! free || deviceModulator (mods, slot, tab) >= 0) continue;
        items.push_back ({ "A NEW " + juce::String (modSourceName (deviceTabSource (tab))) + " MOVES IT", [safe, slot, tab, param]
        {
            if (! safe || safe->fxSlot != slot) return;
            safe->devMods->selectTab (tab);
            safe->devMods->addModulator (param, 0.5f);
        } });
    }
    for (int m = 0; m < kMods; ++m)
    {
        const auto& md = mods.mod[m];
        if (! md.on()) continue;
        bool moves = false;
        for (const auto& r : md.route) moves = moves || (r.valid() && r.target == slot && r.param == param);
        const juce::String who = "MOD " + juce::String (m + 1) + " (" + juce::String (modSourceName (md.source)) + ")";
        if (moves)
        {
            // (priority 5) edit it right here: its tab in this effect's modulation section - or, when it isn't one of the tabs, the
            // MODULATION page on it (the overview of all 32)
            // (CP15 review s9) one no tab shows: in the section too, under MORE (the overflow tab) - the MODULATION page only for an effect
            // with no section
            const int onTab = section || ! modV4Default() ? sectionPlaceOf (slot, m) : -1;   // (M-5: no section - the MODULATION page on it)
            items.push_back ({ "EDIT " + who + (onTab >= 0 ? " - ITS " + juce::String (deviceTabName ((DeviceTab) onTab)) + " TAB HERE" : onTab == -2 ? juce::String (" - ITS MORE TAB HERE") : juce::String (" - ON THE MODULATION PAGE")),
                               [safe, m, slot, onTab]
            {
                if (! safe) return;
                if (onTab >= 0 && safe->fxSlot == slot && safe->devMods != nullptr) safe->devMods->selectTab ((DeviceTab) onTab);
                else if (onTab == -2 && safe->fxSlot == slot && safe->devMods != nullptr) { safe->devMods->showOther (m); safe->devMods->expandIfCramped(); }
                else safe->showMods (m);
            } });
        }
        if (moves)
            items.push_back ({ who + " STOPS MOVING IT", [safe, m, slot, param]
            {
                if (! safe) return;
                safe->editMixer ("MOD " + juce::String (m + 1) + " NO LONGER MOVES IT", false, [m, slot, param] (MixerSettings& ms)
                {
                    for (auto& r : ms.mods.mod[m].route) if (r.valid() && r.target == slot && r.param == param) r = ModRoute {};
                });
                if (safe->onStatus) safe->onStatus ("MOD " + juce::String (m + 1) + " NO LONGER MOVES IT" + stillMovedBy (safe->proc.song, slot, param));   // (PW.6, MOD-01)
            } });
        else if (md.routes() < kModRoutes)
            items.push_back ({ who + " MOVES IT TOO", [safe, m, slot, param, name = deviceRouteName (slotOwner (slot).toStdString(), sl.type, param)]
            {
                if (! safe) return;
                safe->editMixer ("MOD " + juce::String (m + 1) + " TARGET ADDED", false, [m, slot, param, name] (MixerSettings& ms) { addDeviceRoute (ms.mods.mod[m], slot, param, 0.5f, name); });
            } });
    }
    return items;
}

// ---------------------------------------------------------------- automation LEARN
std::vector<float> MixerPage::slotParamValues (int slot)
{
    const auto& s = proc.song.mixer.slot (slot);
    if (s.type == FxType::Plugin)
    {
        if (auto* pe = proc.pluginAt (slot)) return prv::PluginHost::parameterValues (pe->instance());
        return {};
    }
    return std::vector<float> (s.p, s.p + kFxParams);
}

juce::String MixerPage::slotParamName (int slot, int param)
{
    const auto& s = proc.song.mixer.slot (slot);
    if (param == kAutoOnOff)
        return (s.type == FxType::Plugin ? juce::String (s.pluginName) : slotOwner (slot) + " " + juce::String (fxName (s.type))) + ": ON/OFF";
    if (s.type == FxType::Plugin)
    {
        auto* pe = proc.pluginAt (slot);
        return juce::String (s.pluginName) + ": " + (pe ? prv::PluginHost::parameterName (pe->instance(), param) : "#" + juce::String (param));
    }
    const auto& ps = fxParams (s.type);
    return slotOwner (slot) + " " + juce::String (fxName (s.type)) + ": " + (param < (int) ps.size() ? juce::String (ps[(size_t) param].name) : juce::String (param));
}

void MixerPage::armLearn (int knob)
{
    if (learner.armed && learner.what == knob) { learner.cancel(); refresh(); if (onStatus) onStatus ("LEARN CANCELLED"); return; }
    const auto& s = proc.song.mixer.slot (fxSlot);
    if (s.type == FxType::None) { if (onStatus) onStatus ("PICK AN EFFECT FIRST"); refresh(); return; }
    if (s.type == FxType::Plugin && ! proc.pluginLoaded (fxSlot)) { if (onStatus) onStatus ("THE PLUG-IN ISN'T LOADED"); refresh(); return; }
    const int slot = fxSlot;
    learner.arm (knob, [this, slot] { return slotParamValues (slot); });
    if (s.type == FxType::Plugin) editPluginBtn.onClick();   // its window, to move a control in
    if (onStatus) onStatus ("NOW MOVE A CONTROL " + juce::String (s.type == FxType::Plugin ? "IN THE PLUG-IN'S WINDOW" : "ON THIS PAGE") + " FOR TRACK "
                            + juce::String (learnTrackBox.getValue()) + (knob == 0 ? " AUTO A (V)" : " AUTO B (J)") + ", OR CLICK BYPASS TO SWITCH THE EFFECT ON/OFF - LEARN AGAIN CANCELS");
    refresh();
}

void MixerPage::finishLearn (int param)
{
    if (learner.what == 2)
    {
        // MODULATE: the selected modulator moves this control (from where it is now)
        learner.cancel();
        if (param == kAutoOnOff) { refresh(); return; }
        const auto vals = slotParamValues (fxSlot);
        ModRoute r;
        r.target = fxSlot; r.param = param; r.amount = 0.5f;
        r.base = param < (int) vals.size() ? vals[(size_t) param] : 0.5f;
        r.name = ModPage::targetName (proc, fxSlot, param).toStdString();
        modPage->addRoute (r);
        refresh();
        return;
    }
    const int knob = learner.what, tr = learnTrackBox.getValue() - 1;
    const juce::String name = slotParamName (fxSlot, param);
    const AutoTarget t { fxSlot, param, name.toStdString() };
    learner.cancel();
    edit ("TRACK " + juce::String (tr + 1) + (knob == 0 ? " AUTO A = " : " AUTO B = ") + name, false,
          [tr, knob, t] (MixerSettings& m) { m.trackAuto[tr][knob] = t; });
    if (onStatus) onStatus ("TRACK " + juce::String (tr + 1) + (knob == 0 ? " AUTO A (VXX) NOW MOVES " : " AUTO B (JXX) NOW MOVES ") + name
                            + (param == kAutoOnOff ? juce::String (" (00 = OFF, 01-FF = ON)") : juce::String()));
}

void MixerPage::tickStripsNow() { for (auto& st : strips) if (st->isVisible()) st->tick(); }
float MixerPage::stripMeterLevel (int i) const { return i >= 0 && i < (int) strips.size() ? strips[(size_t) i]->fader.levelNow() : 0.0f; }

const FaderMeter* MixerPage::masterMeter() const
{
    for (const auto& s : strips) if (s->kind == MixStrip::Kind::Master) return &s->fader;
    return nullptr;
}

void MixerPage::tickMeters()
{
    // 60 frames a second: the strips' meters - the shared meters as heard now (stages 10 / 11: the pattern's track meters read the same)
    if (currentPage == Page::Strips)
    {
        const auto now = juce::Time::getMillisecondCounter();
        if (now - metersAt > 250u) for (auto& s : strips) s->fader.clearLevels();   // (not on the screen for a while)
        metersAt = now;
        heard = proc.heardMeters (meterClock);
        for (auto& s : strips) if (s->isVisible()) s->tick();
    }
    else meterClock = proc.audibleClock (true) + proc.player.latencySamples();
}

void MixerPage::tick()
{
    if (lowEndOn && currentPage == Page::Strips && ++lowEndTicks >= 15) { lowEndTicks = 0; updateLowEnd(); }
    {
        // the DUCK panel's meter: how far the ducked tracks are down now (it falls back over a few frames)
        const float lowest = proc.player.mixer().duckLowest.exchange (1.0f);
        const float db = lowest < 0.999f ? (float) (20.0 * std::log10 (std::max (1.0e-4f, lowest))) : 0.0f;
        const float shown = std::min (db, duckShownDb * 0.8f);
        if (duckOn && currentPage == Page::Strips && std::abs (shown - duckShownDb) > 0.05f) repaint (duckMeterArea.toNearestInt().expanded (2));
        duckShownDb = shown > -0.05f ? 0.0f : shown;
    }
    if (proc.player.latencySamples() != shownDelay) { shownDelay = proc.player.latencySamples(); repaint (titleArea.toNearestInt()); }
    if (learner.armed && currentPage == Page::Effect)
    {
        const int moved = learner.poll();
        if (moved >= 0) finishLearn (moved);
    }
    if (currentPage == Page::Effect && browsingPlugins)
    {
        const auto st = proc.pluginHost.scanStatus();
        if (st != lastScanStatus) { lastScanStatus = st; repaint (listStatusArea.toNearestInt()); }
        if (proc.pluginHost.isScanning() && (int) proc.pluginHost.effects().size() != listedPluginTotal) refreshPluginList();
    }
    if (currentPage != Page::Strips)
    {
        if (currentPage == Page::Channel) eqGraph.tick();
        if (currentPage == Page::Effect && instSpectrum.isVisible())
        {
            instSpectrum.setInstrument (instrumentOfSlot (fxSlot));
            instSpectrum.tick();
        }
        // keep the meters from holding stale peaks while another page is up
        auto& mx = proc.player.mixer();
        for (auto& p : mx.trackPeak) p.exchange (0.0f);
        for (auto& p : mx.returnPeak) p.exchange (0.0f);
        mx.masterPeakL.exchange (0.0f); mx.masterPeakR.exchange (0.0f);
    }
    if (currentPage == Page::Mods) modPage->tick();
    if (currentPage == Page::Effect && devMods->isVisible()) devMods->tick();   // (WP8: repaints only on a change; the GATE's step too)
    if (eqDial[0].isVisible() && eqGraph.selected >= 0 && eqDockTarget() >= 0)
        for (int c = 0; c < 3; ++c) ringRoundValue (proc, eqDial[c], eqDockTarget(), eqGraph.selected * kModEqPointParams + c);
    else for (auto& d : eqDial) { d.setMod (-1, -1, -1); d.setModSource ({}, {}, false, false); }
    if (currentPage == Page::Effect && ! grMeterArea.isEmpty())
    {
        // (Test Build 6, WP7) the COMPRESSOR's gain reduction: the most since the last look, falling back over a few frames
        const float now = proc.player.mixer().uiFxGr[std::clamp (fxSlot, 0, kTotalSlots - 1)].exchange (0.0f, std::memory_order_relaxed);
        float shown = std::min (now, grShownDb * 0.8f);
        if (shown > -0.05f) shown = 0.0f;
        if (std::abs (shown - grShownDb) > 0.05f) repaint (grMeterArea.expanded (2));
        grShownDb = shown;
    }
    if (currentPage == Page::Effect && ! browsingPlugins)
    {
        // MODULATION rings: the range a control moves in, and where it is now
        const auto& s = proc.song.mixer.slot (fxSlot);
        const auto& mods = proc.song.mixer.mods;
        for (int i = 0; i < kFxParams; ++i)
        {
            float lo = 0, hi = 0, now = 0; bool any = false;
            for (int m = 0; m < kMods; ++m)
            {
                if (! mods.mod[m].on() || mods.mod[m].x.bypass) continue;   // (WP8: a bypassed one moves nothing)
                for (const auto& r : mods.mod[m].route)
                    if (r.valid() && r.target == fxSlot && r.param == i)
                    {
                        any = true;
                        const bool bi = modBipolar (mods.mod[m]);   // (Test Build 6: with an LFO's UNIPOLAR)
                        lo += std::min (r.amount * (bi ? -1.0f : 0.0f), r.amount);
                        hi += std::max (r.amount * (bi ? -1.0f : 0.0f), r.amount);
                        now += r.amount * proc.player.mixer().mods.uiOut[m].load (std::memory_order_relaxed);
                    }
            }
            if (isInstrumentSlot (fxSlot))
            {
                const int ins = instrumentOfSlot (fxSlot);
                for (int k = 0; k < kInstMacros; ++k)
                {
                    const auto& im = proc.song.mixer.instMacro[ins][k];
                    for (const auto& r : im.route)
                        if (r.valid() && r.target == fxSlot && r.param == i)
                        {
                            any = true;
                            lo += std::min (0.0f, r.amount); hi += std::max (0.0f, r.amount);
                            now += r.amount * im.value;
                        }
                }
            }
            // (MOD-V4 B) its bank's routes (the insert's owner's) reach it too - the same ring
            if (const auto br = bankReach (proc, fxSlot, i); br.any) { any = true; lo += br.lo; hi += br.hi; now += br.now; }
            // (Mac feedback MF-004) where the control actually is: the value the engine gave the effect in its last block (after
            // automation, modulation, MACROs and the clamp) - never a simulation; a slot that hasn't played lately (bypassed,
            // switched off, the instrument silent) has no live marker. The range: the routes' reach from the knob's own value
            const auto& me = proc.player.mixer();
            const uint32_t age = me.uiBlocks.load (std::memory_order_relaxed) - me.uiFxEffAt[fxSlot].load (std::memory_order_relaxed);
            const bool live = s.type != FxType::Plugin && age < 16 && me.uiFxEffAt[fxSlot].load (std::memory_order_relaxed) != 0;
            const float eff = live ? me.uiFxEff[fxSlot][i].load (std::memory_order_relaxed) : -1.0f;
            const bool polar = modern::appliesTo (*this) && modern::live().polar();
            const bool moved = polar && live && std::abs (eff - s.p[i]) > 0.002f;   // (automation alone: a marker, no range)
            const bool preview = BankPreview::get().live (proc, bankFor (fxSlot));   // (M-10: stopped, PREVIEW on - the bank's sources, not the engine's)
            if ((any || moved) && s.type != FxType::Plugin)
                param[i]->setMod (juce::jlimit (0.0f, 1.0f, s.p[i] + lo), juce::jlimit (0.0f, 1.0f, s.p[i] + hi),
                                  ! polar ? juce::jlimit (0.0f, 1.0f, s.p[i] + now)        // (other skins: as before)
                                          : preview && any ? juce::jlimit (0.0f, 1.0f, s.p[i] + now)
                                          : live ? juce::jlimit (0.0f, 1.0f, eff) : -2.0f);   // (POLAR: the engine's value; -2: none now)
            else param[i]->setMod (-1, -1, -1);
            dressModKnob (proc, *param[i], fxSlot, i);   // (PW.6)
        }
    }
}

juce::String MixerPage::detachText() const
{
    if (PluginEditorArea::floatingOnly) return editorArea.hasWindow (fxSlot) ? "PLUG-IN WINDOW: IN FRONT" : "OPEN PLUG-IN WINDOW";   // (M-9)
    return slotDetached (fxSlot) ? "ATTACH" : "DETACH";
}

bool MixerPage::keyPressed (const juce::KeyPress& k)
{
    if (fxPresetsShowing()) return fxBrowser->keyPressed (k);
    if (currentPage == Page::Effect && browsingPlugins)
    {
        if (pluginSearch.keyPressed (k)) return true;   // (typing searches)
        const int code = k.getKeyCode();
        if (code == juce::KeyPress::returnKey) { choosePlugin (pluginList.selected); return true; }
        if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
        {
            pluginList.selected = juce::jlimit (0, std::max (0, (int) pluginChoices.size() - 1), pluginList.selected + (code == juce::KeyPress::upKey ? -1 : 1));
            pluginList.ensureVisible (pluginList.selected);
            pluginList.repaint();
            return true;
        }
    }
    if (k == juce::KeyPress::returnKey && loadIntoEmpty()) return true;   // (PW.8 D: as a double-click on it)
    if (k == juce::KeyPress::escapeKey)
    {
        if (paramList.isVisible() && paramList.cancelLearn()) return true;   // (R03: Esc: LEARN off, the page stays)
        if (currentPage == Page::Strips) { if (onClose) onClose(); }
        else backBtn.onClick();
        return true;
    }
    if (k.getKeyCode() == juce::KeyPress::spaceKey)
    {
        if (onPlayStop) onPlayStop (k.getModifiers().isShiftDown());
        return true;
    }
    if (currentPage == Page::Channel && (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey))
    {
        eqGraph.removePoint (eqGraph.selected);
        return true;
    }
    if (currentPage != Page::Strips)
    {
        if (k == juce::KeyPress::leftKey)  { prevBtn.onClick(); return true; }
        if (k == juce::KeyPress::rightKey) { nextBtn.onClick(); return true; }
    }
    const auto mods = k.getModifiers();
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) return false;   // undo etc. go to the main window

    // the computer keyboard plays the current instrument (same keys as the pattern)
    auto& st = proc.editorState;
    const auto ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (ch == '[' || ch == ']')
    {
        st.octave = juce::jlimit (0, 6, st.octave + (ch == ']' ? 1 : -1));
        if (onStatus) onStatus ("OCTAVE " + juce::String (st.octave));
        if (onOctave) onOctave();
        return true;
    }
    if (ch == '-' || ch == '=')
    {
        // previous / next instrument, as in the pattern
        st.instrument = juce::jlimit (0, kMaxInstruments - 1, st.instrument + (ch == '=' ? 1 : -1));
        proc.jamInstrument = st.instrument;
        if (onOctave) onOctave();
        return true;
    }
    static const char* lower = "zsxdcvgbhnjm,l.;/";
    static const char* upper = "q2w3er5t6y7ui9o0p";
    int note = -1;
    for (int i = 0; lower[i]; ++i) if (ch == (juce::juce_wchar) lower[i]) note = st.octave * 12 + i + 1;
    for (int i = 0; upper[i]; ++i) if (ch == (juce::juce_wchar) upper[i]) note = (st.octave + 1) * 12 + i + 1;
    if (note <= 0) return false;
    note = juce::jlimit (1, (int) kNoteMax, note);
    if (heldKeys.count (k.getKeyCode()) == 0)
    {
        heldKeys[k.getKeyCode()] = note;
        proc.withLock ([&] { proc.player.jamNoteOn (note, st.instrument); });
        proc.keyNoteInput (note, true);   // (CAPTURE hears it)
    }
    return true;
}

bool MixerPage::keyStateChanged (bool)
{
    for (auto it = heldKeys.begin(); it != heldKeys.end();)
    {
        if (! juce::KeyPress::isKeyCurrentlyDown (it->first))
        {
            const int n = it->second;
            proc.withLock ([&] { proc.player.jamNoteOff (n); });
            proc.keyNoteInput (n, false);   // (CAPTURE hears it)
            it = heldKeys.erase (it);
        }
        else ++it;
    }
    return false;
}

void MixerPage::releaseNotes()
{
    for (const auto& kv : heldKeys)
    {
        const int n = kv.second;
        proc.withLock ([&] { proc.player.jamNoteOff (n); });
        proc.keyNoteInput (n, false);   // (CAPTURE hears it)
    }
    heldKeys.clear();
}

// ---------------------------------------------------------------------------
juce::String MixerPage::delayText() const
{
    // plug-in delay compensation: how late everything comes out
    const int lat = proc.player.latencySamples();
    if (lat <= 0) return {};
    const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    return "   DELAY " + juce::String (lat * 1000.0 / sr, 1) + " MS (" + juce::String (lat) + ")";
}

juce::String MixerPage::pageTitle() const
{
    switch (currentPage)
    {
        case Page::Channel:
            if (chInstrument >= 0)
                return "INSTRUMENT " + juce::String::toHexString (chInstrument + 1).toUpperCase().paddedLeft ('0', 2) + " "
                     + juce::String (proc.song.instruments[(size_t) chInstrument].name).toUpperCase() + " - EQ AND EFFECTS";
            if (chTrack >= kMixTracks) return "MIXER - " + juce::String (proc.song.mixer.eqChannelName (chTrack)).toUpperCase() + " EQ";   // (CP15 review s7)
            return "MIXER - TRACK " + juce::String (chTrack + 1) + " CHANNEL";
        case Page::Effect:
            if (insetInWindow())   // (PG-021: one of the instrument's own pages, not the MIXER's)
            {
                const int ins = instrumentOfSlot (fxSlot);
                return "INSTRUMENT " + juce::String::toHexString (ins + 1).toUpperCase().paddedLeft ('0', 2) + " "
                     + juce::String (proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, ins)].name).toUpperCase()
                     + " - INSERT " + juce::String (insertOfSlot (fxSlot) + 1);
            }
            return "MIXER - " + slotOwner (fxSlot) + " INSERT " + juce::String (insertOfSlot (fxSlot) + 1);
        case Page::Mods:    return "MIXER - MODULATION";
        default:
        {
            // what the computer keyboard plays here
            const int i = proc.editorState.instrument;
            const auto& in = proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, i)];
            return "MIXER   KEYS PLAY " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " "
                 + juce::String (in.name).toUpperCase() + "  OCT " + juce::String (proc.editorState.octave)
                 + delayText();
        }
    }
}

juce::String MixerPage::effectInfo (FxType t)
{
    switch (t)
    {
        case FxType::Filter:     return "FILTER - RESONANT LOW, BAND OR HIGH-PASS";
        case FxType::Drive:      return "DRIVE - DRIVE, BIT CRUSH, SAMPLE-RATE CUT";
        case FxType::Compressor: return "COMPRESSOR - MIX BELOW 100% FOR PARALLEL";
        case FxType::Delay:      return "DELAY - CLEAN STEREO, SYNC LOCKS IT TO THE TEMPO";
        case FxType::Reverb:     return "REVERB - ON A SEND, KEEP MIX AT 100%";
        case FxType::Chorus:     return "CHORUS - THE ORIGINAL STEREO CHORUS";
        case FxType::Vast:       return "VAST - ECHOES THAT SMEAR INTO A HUGE REVERB";
        case FxType::Space:      return "SPACE - ROOM TO HALL, WITH SHIMMER AND FREEZE";
        case FxType::TapeEcho:   return "TAPE ECHO - 3 HEADS, WOW, FLUTTER, SATURATION";
        case FxType::Ensemble:   return "ENSEMBLE - POLYSYNTH CHORUS AND STRING MACHINE";
        case FxType::Rooms:      return "ROOMS - ROOM, CHAMBER, HALL OR PLATE";
        case FxType::Spring:     return "SPRING - THE AMP'S SPRING TANK, 1 TO 3 SPRINGS";
        case FxType::DubDelay:   return "DUB DELAY - FILTERED FEEDBACK, HOLD TO LOOP IT";
        case FxType::BbdDelay:   return "BBD DELAY - DARK, WARBLY ANALOG ECHO";
        case FxType::Grain:      return "GRAIN DELAY - REVERSED ECHOES OR PITCHED GRAINS";
        case FxType::MultiTap:   return "MULTI-TAP - UP TO 8 ECHOES IN A RHYTHM";
        case FxType::Flanger:    return "FLANGER - JET SWEEPS, THROUGH-ZERO TOO";
        case FxType::Phaser:     return "PHASER - 4, 8 OR 12 STAGES";
        case FxType::Rotary:     return "ROTARY - A SPINNING ORGAN SPEAKER, SLOW / FAST";
        case FxType::Tremolo:    return "TREMOLO - VOLUME, AUTO-PAN OR HARMONIC PULSE";
        case FxType::FreqShift:  return "FREQ SHIFTER - SHIFT EVERY PITCH, OR RING MOD";
        case FxType::AutoFilter: return "AUTO-FILTER - SWEPT BY AN LFO AND THE SOUND";
        case FxType::Dimension:  return "DIMENSION - WIDE, CLEAN STEREO SPACE (4 MODES)";
        case FxType::Morph:      return "MORPH FILTER - VOWELS, COMBS, PHASES: ONE SHAPE INTO ANOTHER";
        case FxType::PhatCrusher: return "PHAT CRUSHER - TUBE AND MECH DRIVE, FILTER, ONE-KNOB SQUASH";
        case FxType::Plugin:     return "VST3 / AU PLUG-IN - ITS OWN WINDOW HAS THE CONTROLS";
        default:                 return "EMPTY SLOT - PICK ONE WITH EFFECT ABOVE";
    }
}

void MixerPage::paint (juce::Graphics& g)
{
    if (modern::appliesTo (*this)) { paintModern (g); return; }
    const auto& sk = Theme::skin;
    const float px = Theme::px;
    g.fillAll (Theme::palFor (*this).panel);
    {
        // (the strips' title gives way to DUCK... and LOW-END CHECK: the instrument's name goes first, then the rest)
        auto t = pageTitle();
        const int room = (int) (titleArea.getWidth() / (px * PixelFont::kCellW));
        if (currentPage == Page::Strips && t.length() > room)
        {
            const int i = proc.editorState.instrument;
            t = "MIXER  KEYS " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " OCT " + juce::String (proc.editorState.octave) + delayText();
            if (t.length() > room) t = "MIXER";
        }
        PixelFont::drawLeft (g, t, titleArea, px, Theme::palFor (*this).ink);
    }

    if (currentPage == Page::Strips)
    {
        if (Theme::outlined())   // (v1.01) each strip on a pane of its own
            for (auto& st : strips)
                if (st != nullptr && st->isVisible())
                    Theme::outlineBox (g, st->getBounds().toFloat().expanded (px * 0.6f), {}, Theme::palFor (*this));
        if (lowEndOn) paintLowEnd (g);
        if (duckOn) paintDuck (g);
        return;
    }
    if (currentPage == Page::Channel)
    {
        {
            const auto& q = const_cast<MixerPage*> (this)->curEq();
            const int b = eqGraph.selected;
            Theme::panelBox (g, bandBox, b >= 0 && q.band[b].used ? "EQ POINT " + juce::String (b + 1) + " OF " + juce::String (q.points()) : juce::String ("EQ"), Theme::palFor (*this));
        }
        Theme::panelBox (g, chInsertsBox, chInstrument >= 0 ? "BUILT-IN EFFECTS" : "INSERTS", Theme::palFor (*this));
        if (chInstrument >= 0)
        {
            // how the instrument's sound goes through
            Theme::panelBox (g, chSendsBox, "IN THIS ORDER", Theme::palFor (*this));
            auto r = chSendsBox.reduced (px * 3);
            r.removeFromTop (px * 10);
            const auto& in = proc.song.instruments[(size_t) chInstrument];
            const bool plug = in.isPlugin();
            juce::StringArray lines { plug ? "1 THE PLUG-IN" : "1 THE SAMPLE",
                                      in.volEnv.on || in.filter != FilterType::Off ? "2 FILTER, ENVELOPES" : "2 FILTER, ENVELOPES (OFF)",
                                      in.hasUtility() ? "3 UTILITY" : "3 UTILITY (OFF)",
                                      in.hasEq() ? "4 THIS EQ" : "4 THIS EQ (FLAT)",
                                      "5 THESE EFFECTS", "6 ITS MIXER TRACK" };
            const float lh = px * 11;
            for (auto& l : lines)
            {
                if (r.getHeight() < lh) break;
                auto fitT = [px] (juce::String t, float w) { const int n = std::max (4, (int) (w / (px * PixelFont::kCellW))); return t.length() > n ? t.substring (0, n - 2) + ".." : t; };
                PixelFont::drawLeft (g, fitT (l, r.getWidth()), r.removeFromTop (lh), px, l.contains ("(") ? Theme::palFor (*this).faint : Theme::palFor (*this).ink);
            }
            if (! chMacroBox.isEmpty()) Theme::panelBox (g, chMacroBox, "MACROS", Theme::palFor (*this));
            return;
        }
        if (eqOnlyPage()) return;   // (item 12 / CP15 review s7: an EQ page - a group's, a return's, the master's on any skin)
        Theme::panelBox (g, chSendsBox, "SENDS AND FADER", Theme::palFor (*this));
        Theme::panelBox (g, chAutoBox, "AUTOMATION KNOBS", Theme::palFor (*this));
        {
            auto fitT = [px] (juce::String t, float w) {
                const int n0 = std::max (4, (int) (w / (px * PixelFont::kCellW)));
                if (t.length() > n0 && t.contains (": ") && t.indexOf (": ") != t.lastIndexOf (": "))   // "A (V): PLUG: PARAM" -> "A (V): PARAM"
                    t = t.upToFirstOccurrenceOf (": ", true, false) + t.fromLastOccurrenceOf (": ", false, false);
                const int n = std::max (4, (int) (w / (px * PixelFont::kCellW))); return t.length() > n ? t.substring (0, n - 2) + ".." : t; };
            const auto& a = proc.song.mixer.trackAuto[chTrack][0];
            const auto& b = proc.song.mixer.trackAuto[chTrack][1];
            PixelFont::drawLeft (g, fitT ("A (V): " + (a.valid() ? juce::String (a.name) : juce::String ("NOT SET")), chAutoA.getWidth() - px * 2), chAutoA.withTrimmedLeft (px), px, a.valid() ? Theme::palFor (*this).ink : Theme::palFor (*this).faint);
            PixelFont::drawLeft (g, fitT ("B (J): " + (b.valid() ? juce::String (b.name) : juce::String ("NOT SET")), chAutoB.getWidth() - px * 2), chAutoB.withTrimmedLeft (px), px, b.valid() ? Theme::palFor (*this).ink : Theme::palFor (*this).faint);
        }
        return;
    }
    if (currentPage == Page::Mods) return;   // (the MODULATION page draws itself)
    // effect page: parameter names next to the controls are in the sliders; info line
    const auto& s = proc.song.mixer.slot (fxSlot);
    g.setColour (sk.bg);
    g.fillRect (fxInfoArea);
    Theme::bevel (g, fxInfoArea, false, std::max (1.0f, px * 0.5f), Theme::palFor (*this));
    auto fit = [px] (juce::String t, float w) { const int n = std::max (4, (int) (w / (px * PixelFont::kCellW))); return t.length() > n ? t.substring (0, n - 2) + ".." : t; };
    juce::String info = browsingPlugins ? juce::String ("DOUBLE-CLICK A PLUG-IN TO LOAD IT") : effectInfo (s.type);
    PixelFont::drawCentred (g, fit (info, fxInfoArea.getWidth() - px * 4), fxInfoArea, px, sk.text);

    if (! browsingPlugins && s.type != FxType::None)
    {
        auto fitL = [px] (juce::String t, float w) { const int n = std::max (4, (int) (w / (px * PixelFont::kCellW))); return t.length() > n ? t.substring (0, n - 2) + ".." : t; };
        const int tr = learnTrackBox.getValue() - 1;
        const auto& a = proc.song.mixer.trackAuto[tr][0];
        const auto& b = proc.song.mixer.trackAuto[tr][1];
        const juce::String t = learner.armed ? juce::String ("MOVE A CONTROL, OR CLICK BYPASS")
                             : [&] {
                                   const int room = (int) (learnInfoArea.getWidth() / (px * PixelFont::kCellW)) / 2 - 4;
                                   return "A: " + (a.valid() ? shortTargetName (a.name, room) : juce::String ("-"))
                                        + "  B: " + (b.valid() ? shortTargetName (b.name, room) : juce::String ("-")); }();
        PixelFont::drawLeft (g, fitL (t, learnInfoArea.getWidth()), learnInfoArea, px, Theme::palFor (*this).ink);
    }
    if (pickingEffect) return;
    if (browsingPlugins)
    {
        PluginSearchBar::polarListBox (g, pluginList.getBounds().toFloat(), "PLUG-IN EFFECTS");
        const auto st = proc.pluginHost.scanStatus();
        const juce::String t = proc.pluginHost.isScanning() || st.isNotEmpty() ? st
                             : juce::String ((int) pluginChoices.size()) + (pluginSearch.query.isNotEmpty() || pluginSearch.favouritesOnly ? " FOUND" : " EFFECT PLUG-INS")
                               + " - RIGHT-CLICK ONE TO STAR IT";
        PixelFont::drawLeft (g, fit (t, listStatusArea.getWidth()), listStatusArea, px, Theme::palFor (*this).ink);
    }
    else if (s.type == FxType::Plugin)
    {
        // which plug-in, and whether it's running
        auto r = pluginInfoArea;
        const float lh = px * 11;
        juce::PluginDescription d;
        const bool known = proc.pluginHost.findDescription (s.pluginKey, d);
        auto* pe = proc.pluginAt (fxSlot);
        juce::StringArray lines;
        lines.add (juce::String (s.pluginName));
        if (known) lines.add ("BY " + d.manufacturerName.toUpperCase() + "  -  " + (d.pluginFormatName == "AudioUnit" ? juce::String ("AU") : d.pluginFormatName.toUpperCase()));
        if (pe != nullptr)
        {
            const int lat = pe->instance().getLatencySamples();
            const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
            lines.add (lat > 0 ? "LATENCY " + juce::String (lat * 1000.0 / sr, 1) + " MS - COMPENSATED" : juce::String ("NO LATENCY"));
        }
        else
        {
            const auto err = proc.pluginHost.lastError (s.pluginKey);
            lines.add ("MISSING: " + (err.isNotEmpty() ? err : juce::String ("NOT LOADED")));
            lines.add ("AUDIO PASSES THROUGH; ITS SETTINGS ARE KEPT IN THE SONG");
        }
        for (auto& l : lines)
        {
            auto row = r.removeFromTop (lh);
            PixelFont::drawLeft (g, fit (l, row.getWidth()), row, px, (&l == &lines.getReference (0)) ? Theme::palFor (*this).ink : Theme::palFor (*this).ink);
        }
    }
}

// (Beta 2) the mixer in MUTATOR / POLAR: the same areas and words as the retro paint above, drawn with the design system -
// (Test Build 6, WP4 / PG-027) a built-in effect's module accent, by what it does (restrained: drawn at the module border's strength)
juce::Colour MixerPage::fxAccent (FxType t, juce::Colour filterCyan)
{
    switch (t)
    {
        case FxType::Filter: case FxType::AutoFilter: case FxType::Morph: return filterCyan;                       // filters
        case FxType::PhatCrusher: return pc (0xffd9a441);                                                // distortion / saturation: amber
        case FxType::Drive: return pc (0xffc98a55);                                                      // vintage degradation (DRIVE / CRUSH): muted orange
        case FxType::Delay: case FxType::TapeEcho: case FxType::DubDelay: case FxType::BbdDelay:
        case FxType::Grain: case FxType::MultiTap: return pc (0xff5a8fdc);                               // delays: blue
        case FxType::Reverb: case FxType::Vast: case FxType::Space: case FxType::Rooms: case FxType::Spring:
            return pc (0xff9a7ad8);                                                                      // reverbs: violet
        case FxType::Compressor: return pc (0xffbfa65e);                                                 // dynamics: muted gold
        case FxType::Chorus: case FxType::Ensemble: case FxType::Flanger: case FxType::Phaser: case FxType::Rotary:
        case FxType::Tremolo: case FxType::FreqShift: case FxType::Dimension: return pc (0xff3fbfac);   // modulation: turquoise
        default: return filterCyan;
    }
}

// plates with titles for the boxes, screens for the readouts, the tokens' type and colours. Layout and controls unchanged.
void MixerPage::paintModern (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    M::paint::window (g, getLocalBounds().toFloat(), T);
    if (T.polar() && currentPage != Page::Strips)
    {
        juce::String after; const auto t = polarTitle (after);
        g.fillAll (T.window);
        M::polar::pageTitle (g, titleArea, T, t, after);
        if (currentPage == Page::Effect) { paintEffectPolar (g); return; }
    }
    // (Test Build 4, Feature Update 5) POLAR: an instrument's EQ / FX page in the page area is a module of its own, as the side panels are
    if (T.polar() && insetInWindow() && false) M::paint::plate (g, getLocalBounds().toFloat().reduced (T.s (2)), T);
    const auto f = T.label (px * 7.0f);
    const auto body = T.labelLight (px * 7.0f);
    auto fits = [&] (juce::String t, float w, const juce::Font& font)
    {
        while (t.length() > 4 && juce::GlyphArrangement::getStringWidth (font, t) > w) t = t.dropLastCharacters (3) + "..";
        return t;
    };
    auto textL = [&] (const juce::String& t, juce::Rectangle<float> a, juce::Colour c, const juce::Font& font)
    { M::paint::text (g, fits (T.caps (t), a.getWidth(), font), a, font, c, juce::Justification::centredLeft, T.letterSpacing); };
    auto box = [&] (juce::Rectangle<float> a, const juce::String& title)
    {
        if (a.isEmpty()) return;
        M::paint::plate (g, a, T);
        M::paint::sectionTitle (g, a.withHeight (px * 11).reduced (px * 2, 0), T, T.caps (title));
    };
    // (Test Build 6, WP4 / PG-027) POLAR: a built-in effect's knobs in a module of their own, its border in the effect's
    // restrained accent (the modular border's strength; the selected control keeps the stronger cyan light)
    if (T.polar() && ! fxKnobGrid.isEmpty() && (param[0]->isVisible() || paramToggle[0]->isVisible()))
    {
        const auto type = proc.song.mixer.slot (fxSlot).type;
        const auto accent = fxAccent (type, T.onRim);
        const auto frame = fxKnobGrid.toFloat().expanded (px * 3.0f, px * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.fillRoundedRectangle (frame, px * 2.0f);
        juce::Path edge; edge.addRoundedRectangle (frame, px * 2.0f);
        M::paint::glowStroke (g, edge, accent, T.s (1), T.s (4), 0.10f);
        g.setColour (accent.withAlpha (0.38f));
        g.strokePath (edge, juce::PathStrokeType (std::max (1.0f, T.s (1.1f))));
        if (! grMeterArea.isEmpty() && type == FxType::Compressor)
        {
            // (Test Build 6, WP7) GAIN REDUCTION: its name over it and the dB under it, as a knob's; the meter fills down to 24 dB
            auto a = grMeterArea.toFloat();
            const float nameH = std::min (a.getHeight() * 0.24f, px * 8.0f);
            M::paint::text (g, "GAIN RED", a.removeFromTop (nameH), T.mono (nameH * 0.78f), T.text, juce::Justification::centred);
            auto valBox = a.removeFromBottom (nameH * 1.15f).reduced (a.getWidth() * 0.14f, 0);
            M::paint::well (g, valBox, T);
            M::paint::text (g, grShownDb < -0.05f ? juce::String (grShownDb, 1) + " DB" : juce::String ("0 DB"), valBox, T.mono (nameH * 0.74f), T.text,
                            juce::Justification::centred);
            a.removeFromBottom (px * 1.5f);
            const float w = std::min (a.getWidth() * 0.34f, px * 10.0f);
            const auto bar = juce::Rectangle<float> (w, a.getHeight() * 0.92f).withCentre (a.getCentre());
            M::paint::well (g, bar.expanded (px * 0.8f), T, true);
            const float f = std::clamp (-grShownDb / 24.0f, 0.0f, 1.0f);
            g.setColour (pc (0xffe0a020));
            g.fillRect (bar.withHeight (bar.getHeight() * f));   // (from the top down, as gain reduction meters read)
            g.setColour (T.text.withAlpha (0.5f));
            for (int db : { 6, 12, 18 })
            {
                const float y = bar.getY() + bar.getHeight() * (float) db / 24.0f;
                g.drawHorizontalLine ((int) y, bar.getRight() + px * 1.0f, bar.getRight() + px * 3.0f);
            }
        }
    }
    if (! T.polar())
    {
        auto t = pageTitle();
        const auto big = T.label (std::min (titleArea.getHeight() * 0.9f, px * 9.0f));
        if (currentPage == Page::Strips && juce::GlyphArrangement::getStringWidth (big, t) > titleArea.getWidth())
        {
            const int i = proc.editorState.instrument;
            t = "MIXER  KEYS " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " OCT " + juce::String (proc.editorState.octave) + delayText();
            if (juce::GlyphArrangement::getStringWidth (big, t) > titleArea.getWidth()) t = "MIXER";
        }
        auto f = big;   // (CP16 review s4) a narrow window: "MIXER" a size smaller rather than cut
        const float w = juce::GlyphArrangement::getStringWidth (f, T.caps (t));
        if (w > titleArea.getWidth() && w > 0) f = f.withHeight (std::max (f.getHeight() * 0.5f, f.getHeight() * titleArea.getWidth() / w));
        M::paint::text (g, T.caps (t), titleArea, f, T.accent, juce::Justification::centredLeft, T.letterSpacing);
    }
    if (currentPage == Page::Strips && T.polar())
    {
        namespace P = M::polar;
        g.fillAll (T.window);
        P::pageTitle (g, titleArea, T, groupsViewShown() ? "SUBGROUP MIXER" : "MIXER", pageTitle().fromFirstOccurrenceOf ("KEYS", true, false));
        g.setColour (P::col::of (0x1f2934)); g.fillRoundedRectangle (toolBox, T.s (4)); g.setColour (P::col::of (0x3e515e)); g.drawRoundedRectangle (toolBox.reduced (0.5f), T.s (4), 1.0f);
        const int wd = stripWidthNow(), nt = std::max (1, proc.song.numTracks); const bool gv = groupsViewShown();
        const int n = gv ? 8 : nt, per = gv ? (wd == 0 ? 4 : 8) : wd == 2 ? nt : wd == 0 ? 4 : 8, at = gv ? (wd == 0 ? groupBank4 : 0) : wd == 2 ? 0 : wd == 0 ? stripBank4 : stripPage;
        M::paint::text (g, juce::String (at * per + 1).paddedLeft ('0', 2) + juce::String::fromUTF8 ("\xe2\x80\x93") + juce::String (std::min (n, (at + 1) * per)).paddedLeft ('0', 2), bankArea, T.label (P::css (14)), P::col::of (0xc8eef9), juce::Justification::centred);
        juce::String who; const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
        if (stripPicked < kEqChannelGroup0) { who = "TRK " + juce::String (stripPicked + 1).paddedLeft ('0', 2); if (stripPicked < kMaxTracks && ! proc.song.trackNames[(size_t) stripPicked].empty()) who << dot << juce::String (proc.song.trackNames[(size_t) stripPicked]).toUpperCase(); }
        else if (stripPicked < kEqChannelReturn0) { const auto& gr = proc.song.mixer.group[stripPicked - kEqChannelGroup0]; who = "GROUP " + juce::String (stripPicked - kEqChannelGroup0 + 1) + (gr.name.empty() ? juce::String() : dot + juce::String (gr.name).toUpperCase()); }
        else who = juce::String (proc.song.mixer.eqChannelName (stripPicked)).toUpperCase();
        M::paint::text (g, who, pickArea, T.label (P::css (13)), P::col::of (0x65d2f4), juce::Justification::centredLeft);
        if (lowEndOn) paintLowEnd (g);
        if (duckOn) paintDuck (g);
        return;
    }
    if (currentPage == Page::Strips)
    {
        if (lowEndOn) paintLowEnd (g);
        if (duckOn) paintDuck (g);
        return;
    }
    if (currentPage == Page::Channel)
    {
        {
            const auto& q = curEq();
            const int b = eqGraph.selected;
            if (T.polar() && eqOnlyPage()) { M::polar::module (g, bandBox, T); M::polar::moduleHeading (g, bandBox.withHeight (T.s (33)).reduced (T.s (9), 0).translated (0, T.s (2)), T, b >= 0 && q.band[b].used ? juce::String::fromUTF8 ("EQ \xc2\xb7 POINT ") + juce::String (b + 1) + " OF " + juce::String (q.points()) : juce::String ("EQ")); }
            else box (bandBox, b >= 0 && q.band[b].used ? "EQ POINT " + juce::String (b + 1) + " OF " + juce::String (q.points()) : juce::String ("EQ"));
        }
        if (eqOnlyPage()) return;   // (the EQ page: the EQ only - an instrument's, and under POLAR a track's: item 12)
        box (chInsertsBox, chInstrument >= 0 ? "BUILT-IN EFFECTS" : "INSERTS");
        if (chInstrument >= 0)
        {
            box (chSendsBox, "IN THIS ORDER");
            auto r = chSendsBox.reduced (px * 3);
            r.removeFromTop (px * 10);
            const auto& in = proc.song.instruments[(size_t) chInstrument];
            const bool plug = in.isPlugin();
            juce::StringArray lines { plug ? "1 THE PLUG-IN" : "1 THE SAMPLE",
                                      in.volEnv.on || in.filter != FilterType::Off ? "2 FILTER, ENVELOPES" : "2 FILTER, ENVELOPES (OFF)",
                                      in.hasUtility() ? "3 UTILITY" : "3 UTILITY (OFF)",
                                      in.hasEq() ? "4 THIS EQ" : "4 THIS EQ (FLAT)",
                                      "5 THESE EFFECTS", "6 ITS MIXER TRACK" };
            const float lh = px * 11;
            for (auto& l : lines)
            {
                if (r.getHeight() < lh) break;
                textL (l, r.removeFromTop (lh), l.contains ("(") ? T.muted : T.text, body);
            }
            if (! chMacroBox.isEmpty()) box (chMacroBox, "MACROS");
            return;
        }
        box (chSendsBox, "SENDS AND FADER");
        box (chAutoBox, "AUTOMATION KNOBS");
        const auto& a = proc.song.mixer.trackAuto[chTrack][0];
        const auto& b = proc.song.mixer.trackAuto[chTrack][1];
        textL ("A (V): " + (a.valid() ? juce::String (a.name) : juce::String ("NOT SET")), chAutoA.withTrimmedLeft (px), a.valid() ? T.text : T.muted, body);
        textL ("B (J): " + (b.valid() ? juce::String (b.name) : juce::String ("NOT SET")), chAutoB.withTrimmedLeft (px), b.valid() ? T.text : T.muted, body);
        return;
    }
    if (currentPage == Page::Mods) return;   // (the MODULATION page draws itself)
    if (fxView()) { if (! chMacroBox.isEmpty()) box (chMacroBox, {}); paintSignalPath (g); }
    // (TB4 owner feedback) the plug-in's own editor in a recessed panel, as on the instrument plug-in page
    if (fxView() && editorArea.isVisible() && ! editorArea.getBounds().isEmpty()) M::paint::well (g, editorArea.getBounds().toFloat(), T, true);
    const auto& s = proc.song.mixer.slot (fxSlot);
    M::paint::well (g, fxInfoArea, T, true);
    {
        const juce::String info = browsingPlugins ? juce::String ("DOUBLE-CLICK A PLUG-IN TO LOAD IT")
                                : s.type == FxType::Plugin && fxView() ? juce::String (PluginEditorArea::floatingOnly ? "VST3 / AU PLUG-IN - ITS EDITOR IN ITS OWN WINDOW, ITS PARAMETERS BELOW"   // (M-9)
                                                                                                                      : "VST3 / AU PLUG-IN - ITS OWN EDITOR BELOW, OR IN ITS WINDOW (DETACH)")   // (TB4 owner feedback)
                                : effectInfo (s.type);
        M::paint::text (g, fits (T.caps (info), fxInfoArea.getWidth() - px * 4, body), fxInfoArea, body, T.text, juce::Justification::centred, T.letterSpacing);
    }
    if (! browsingPlugins && s.type != FxType::None)
    {
        const int tr = learnTrackBox.getValue() - 1;
        const auto& a = proc.song.mixer.trackAuto[tr][0];
        const auto& b = proc.song.mixer.trackAuto[tr][1];
        const int room = (int) (learnInfoArea.getWidth() / (px * PixelFont::kCellW)) / 2 - 4;
        const juce::String t = learner.armed ? juce::String ("MOVE A CONTROL, OR CLICK BYPASS")
                             : "A: " + (a.valid() ? shortTargetName (a.name, room) : juce::String ("-")) + "  B: " + (b.valid() ? shortTargetName (b.name, room) : juce::String ("-"));
        textL (t, learnInfoArea, learner.armed ? T.accent : T.text, body);
    }
    if (browsingPlugins)
    {
        const auto st = proc.pluginHost.scanStatus();
        const juce::String t = proc.pluginHost.isScanning() || st.isNotEmpty() ? st
                             : juce::String ((int) pluginChoices.size()) + (pluginSearch.query.isNotEmpty() || pluginSearch.favouritesOnly ? " FOUND" : " EFFECT PLUG-INS")
                               + " - RIGHT-CLICK ONE TO STAR IT";
        textL (t, listStatusArea, T.text, body);
    }
    else if (s.type == FxType::Plugin)
    {
        auto r = pluginInfoArea;
        const float lh = px * 11;
        juce::PluginDescription d;
        const bool known = proc.pluginHost.findDescription (s.pluginKey, d);
        auto* pe = proc.pluginAt (fxSlot);
        juce::StringArray lines;
        lines.add (juce::String (s.pluginName));
        if (known) lines.add ("BY " + d.manufacturerName.toUpperCase() + "  -  " + (d.pluginFormatName == "AudioUnit" ? juce::String ("AU") : d.pluginFormatName.toUpperCase()));
        if (pe != nullptr)
        {
            const int lat = pe->instance().getLatencySamples();
            const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
            lines.add (lat > 0 ? "LATENCY " + juce::String (lat * 1000.0 / sr, 1) + " MS - COMPENSATED" : juce::String ("NO LATENCY"));
        }
        else
        {
            const auto err = proc.pluginHost.lastError (s.pluginKey);
            lines.add ("MISSING: " + (err.isNotEmpty() ? err : juce::String ("NOT LOADED")));
            lines.add ("AUDIO PASSES THROUGH; ITS SETTINGS ARE KEPT IN THE SONG");
        }
        if (fxView() && pe != nullptr)
        {
            // (TB4 owner feedback, NEW-038) where its editor is when it isn't in this page
            const bool big = editorArea.tooBig();
            if (slotDetached (fxSlot)) lines.add (big ? juce::String ("IN ITS OWN WINDOW: ITS EDITOR IS BIGGER THAN THIS PAGE")
                                                      : juce::String ("IN ITS OWN WINDOW - ATTACH BRINGS IT BACK HERE"));
            else if (big) lines.add ("ITS EDITOR IS BIGGER THAN THIS PAGE - DETACH SHOWS IT IN ITS OWN WINDOW");
        }
        for (int i = 0; i < lines.size(); ++i) textL (lines[i], r.removeFromTop (lh), i == 0 ? T.accent : T.text, i == 0 ? f : body);
    }
}

void MixerPage::resized()
{
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    auto r = getLocalBounds().reduced (gap);

    if (polar() && currentPage == Page::Strips) { layoutStripsPolar (getLocalBounds()); return; }
    if (polar() && currentPage != Page::Strips)
    {
        layoutHeadPolar (r);
        if (currentPage == Page::Channel) layoutChannel (r); else if (currentPage == Page::Mods) modPage->setBounds (r); else layoutEffect (r);
        if (fxBrowser != nullptr) { fxBrowser->setBounds (r); if (currentPage != Page::Effect && fxBrowser->isVisible()) { endAudition (true); fxBrowser->setVisible (false); } }
        return;
    }
    auto head = r.removeFromTop (rowH);
    const bool inset = insetInWindow();   // (PG-021: no CLOSE / BACK; the title has the row)
    if (! inset) { closeBtn.setBounds (head.removeFromRight (charsW (5))); head.removeFromRight (gap); }
    if (currentPage == Page::Strips)
    {
        // (CP16 review s4) each key as wide as its words need (POLAR's condensed type; the pixel skins' cells otherwise); in a window too
        // narrow for them all the right-hand keys take their short names, so FULL / FADERS, the tabs and the title keep their room
        const juce::String mp = meterPt == 0 ? "POST" : meterPt == 1 ? "PRE" : "INPUT";
        const bool mod = modern::appliesTo (*this);
        auto keyW = [&] (const juce::String& words, int chars)
        {
            if (! mod) return charsW (chars);
            const auto& T = modern::live();
            return (int) std::ceil (juce::GlyphArrangement::getStringWidth (T.label (22.0f), T.caps (words)) + T.s (30));
        };
        struct K { PixButton* b; juce::String longT, shortT; int longC, shortC; };
        K right[] = { { &resetAllBtn, "RESET MIXER", "RESET", 11, 5 }, { &modsBtn, dockBelow ? "CLOSE MODULATION" : "MODULATION", dockBelow ? "CLOSE MODS" : "MODS", dockBelow ? 16 : 10, dockBelow ? 10 : 4 },
                      { &meterBtn, "METER: " + mp, "M: " + mp, 12, 8 }, { &lowEndBtn, "LOW-END CHECK", "LOW END", 13, 7 } };
        int fixedW = keyW ("FULL", 4) + keyW ("FADERS", 6) + keyW ("DUCK", 4) + (groupsBtn.isVisible() ? keyW ("GROUPS", 6) : 0)
                   + (stripTab[0].isVisible() ? keyW ("ALL 16", 7) + 2 * keyW ("9-16", 5) + 6 * gap : 0)
                   + (stripPageBtn.isVisible() ? keyW ("TRACKS 9-16", 12) : 0) + 12 * gap + keyW ("MIXER", 6);
        int longW = 0; for (auto& k : right) longW += keyW (k.longT, k.longC);
        const bool tight = head.getWidth() - fixedW - longW < 0;
        for (auto& k : right)
        {
            if (k.b == &modsBtn) k.b->setButtonText (k.longT);   // (PW.6: MODULATION / CLOSE MODULATION)
            if (tight) k.b->getProperties().set ("prvShort", k.shortT); else k.b->getProperties().remove ("prvShort");
            k.b->setBounds (head.removeFromRight (tight ? keyW (k.shortT, k.shortC) : keyW (k.longT, k.longC))); head.removeFromRight (gap);
        }
        // (item 13, owner testing 22 Dec 2026) GROUPS right beside DUCK
        if (groupsBtn.isVisible()) { groupsBtn.setBounds (head.removeFromRight (keyW ("GROUPS", 6))); head.removeFromRight (gap); }
        duckBtn.setBounds (head.removeFromRight (keyW ("DUCK", 4))); head.removeFromRight (gap);
        if (stripPageBtn.isVisible()) { stripPageBtn.setBounds (head.removeFromRight (keyW ("TRACKS 9-16", 12))); head.removeFromRight (gap); }
        if (stripTab[0].isVisible())
        {
            // (MF-002) the three tabs side by side, where the TRACKS key was
            head.removeFromRight (gap * 2);
            for (int v = 2; v >= 0; --v) { stripTab[v].setBounds (head.removeFromRight (v == 2 ? keyW ("ALL 16", 7) : keyW ("9-16", 5))); if (v > 0) head.removeFromRight (gap); }
            head.removeFromRight (gap * 2);
        }
        // (CP16 review s4) FULL / FADERS, left of the bank tabs
        fadersBtn.setBounds (head.removeFromRight (keyW ("FADERS", 6))); head.removeFromRight (gap / 2);
        fullBtn.setBounds (head.removeFromRight (keyW ("FULL", 4))); head.removeFromRight (gap * 2);
    }
    else
    {
        if (! inset) { backBtn.setBounds (head.removeFromRight (charsW (4))); head.removeFromRight (gap * 3); }
        nextBtn.setBounds (head.removeFromRight (charsW (1) + gap)); head.removeFromRight (gap);
        prevBtn.setBounds (head.removeFromRight (charsW (1) + gap)); head.removeFromRight (gap);
    }
    titleArea = head.toFloat();
    r.removeFromTop (gap);

    if (currentPage == Page::Strips) layoutStrips (r);
    else if (currentPage == Page::Channel) layoutChannel (r);
    else if (currentPage == Page::Mods) modPage->setBounds (r);
    else layoutEffect (r);
    // (Test Build 6, WP11) the FX preset browser covers the effect page while it is open
    if (fxBrowser != nullptr) { fxBrowser->setBounds (r); if (currentPage != Page::Effect && fxBrowser->isVisible()) { endAudition (true); fxBrowser->setVisible (false); } }
}

// ---- DUCK and the LOW-END CHECK
float MixerPage::duckReleaseMs (float v) { return 20.0f * std::pow (50.0f, std::clamp (v, 0.0f, 1.0f)); }
float MixerPage::duckReleaseSlider (float ms) { return std::clamp (std::log (std::max (20.0f, ms) / 20.0f) / std::log (50.0f), 0.0f, 1.0f); }

void MixerPage::setDuckPanel (bool on)
{
    duckOn = on;
    if (on && lowEndOn) { lowEndOn = false; lowEndBtn.setToggleState (false, juce::dontSendNotification); }
    duckBtn.setToggleState (on, juce::dontSendNotification);
    if (on && onStatus)
        onStatus (proc.song.mixer.duck.on() ? juce::String ("DUCK: THE TOP ROW'S HITS TURN THE BOTTOM ROW DOWN")
                                            : juce::String ("DUCK: PICK THE KICK'S TRACK ON TOP, THEN WHAT DIPS UNDER IT"));
    updateVisibility();
    refresh();
}

void MixerPage::toggleDuckTrack (bool trigger, int t)
{
    if (t < 0 || t >= kMixTracks) return;
    const auto bit = 1u << t;
    const bool wasOn = ((trigger ? proc.song.mixer.duck.from : proc.song.mixer.duck.to) & bit) != 0;
    if (! edit (trigger ? "DUCK TRIGGER" : "DUCKED TRACK", false, [&] (MixerSettings& m)
    {
        auto& d = m.duck;
        if (trigger) { d.from ^= bit; if (! wasOn) d.to &= ~bit; }   // (a new trigger doesn't duck itself)
        else         { d.to ^= bit;   if (! wasOn) d.from &= ~bit; }
    }))
        return;   // (CP18 review s2: refused by rule 1 - the status says why)
    if (proc.song.mixer.duck.suspended == 0) { duckWhy.clear(); resized(); }
    const auto& d = proc.song.mixer.duck;
    if (onStatus)
    {
        if (d.from == 0) onStatus ("DUCK: NO TRIGGER YET - CLICK THE KICK'S TRACK IN THE TOP ROW");
        else if (d.to == 0) onStatus ("DUCK: NOTHING DIPS YET - CLICK TRACKS IN THE BOTTOM ROW, OR ALL THE OTHERS");
        else onStatus ("TRACK " + juce::String (t + 1) + (trigger ? (wasOn ? " NO LONGER TRIGGERS THE DUCK" : " TRIGGERS THE DUCK")
                                                                  : (wasOn ? " NO LONGER DIPS" : " DIPS UNDER THE TRIGGERS")));
    }
}

void MixerPage::toggleDuckGroup (int g)
{
    if (g < 0 || g >= kGroups) return;
    const auto bit = (uint8_t) (1u << g);
    const auto& d = proc.song.mixer.duck;
    const juce::String gname (duckrules::nodeName (proc.song.mixer, duckrules::kGroup0 + g));
    if ((d.suspended & bit) != 0)
    {
        // a suspended group duck (a file asked for it, rule 1 can't play it): off - one undo step; click again to ask for it afresh
        edit (gname + " DUCK OFF", false, [bit] (MixerSettings& m) { m.duck.toGroups = (uint8_t) (m.duck.toGroups & ~bit); m.duck.suspended = (uint8_t) (m.duck.suspended & ~bit); });
        if (proc.song.mixer.duck.suspended == 0) { duckWhy.clear(); resized(); }
        if (onStatus) onStatus (gname + "'S SUSPENDED DUCK TURNED OFF (UNDO TO GET IT BACK) - CLICK IT AGAIN TO DUCK THE GROUP, IF THE ROUTING ALLOWS");
        return;
    }
    const bool wasOn = (d.toGroups & bit) != 0;
    if (! edit (wasOn ? "UNDUCK " + gname : "DUCK " + gname, false, [bit, wasOn] (MixerSettings& m) { m.duck.toGroups = (uint8_t) (wasOn ? (m.duck.toGroups & ~bit) : (m.duck.toGroups | bit)); }))
        return;   // (refused: the status and the panel say why and what to change)
    duckWhy.clear(); resized();
    if (onStatus)
    {
        if (proc.song.mixer.duck.from == 0) onStatus (gname + " WILL DIP - NOW PICK THE TRIGGER (THE KICK'S TRACK) IN THE TOP ROW");
        else onStatus (gname + (wasOn ? " NO LONGER DIPS" : " DIPS UNDER THE TRIGGERS - AFTER ITS EFFECTS, LINED UP WITH THE TRIGGER AS HEARD"));
    }
}

void MixerPage::setDuckLineUp (bool on)
{
    if (proc.song.mixer.duck.aligned == on) return;
    edit (on ? "DUCK LINE UP ON" : "DUCK LINE UP OFF", false, [on] (MixerSettings& m) { m.duck.aligned = on; });
    if (onStatus) onStatus (on ? juce::String ("LINE UP: THE DUCKED TRACKS DIP WITH THE TRIGGER AS HEARD (SAVED WITH THE SONG; UNDO TO GO BACK)")
                               : juce::String ("LINE UP OFF: THE DUCKED TRACKS DIP AS EARLIER VERSIONS PLAYED THEM - A LITTLE EARLY WHEN EFFECTS ADD DELAY"));
}

void MixerPage::duckAllOthers()
{
    const int n = std::clamp (proc.song.numTracks, 1, kMixTracks);
    if (proc.song.mixer.duck.from == 0) { if (onStatus) onStatus ("DUCK: PICK THE TRIGGER FIRST - THE KICK'S TRACK IN THE TOP ROW"); return; }
    if (! edit ("DUCK ALL THE OTHERS", false, [n] (MixerSettings& m)
    {
        m.duck.to = ((1u << n) - 1u) & ~m.duck.from;
    }))
        return;
    if (onStatus) onStatus ("DUCK: EVERY TRACK BUT THE TRIGGERS DIPS");
}

void MixerPage::clearDuck()
{
    edit ("CLEAR THE DUCK", false, [] (MixerSettings& m) { m.duck.from = 0; m.duck.to = 0; m.duck.toGroups = 0; m.duck.suspended = 0; });
    duckWhy.clear(); resized();
    if (onStatus) onStatus ("DUCK CLEARED (UNDO TO GET IT BACK)");
}

void MixerPage::setDuckDepth (float v)   { edit ("DUCK DEPTH", true, [v] (MixerSettings& m) { m.duck.depth = std::clamp (v, 0.0f, 1.0f); }); }
void MixerPage::setDuckRelease (float v) { edit ("DUCK RELEASE", true, [v] (MixerSettings& m) { m.duck.releaseMs = duckReleaseMs (v); }); }

void MixerPage::refreshDuck()
{
    const auto& d = proc.song.mixer.duck;
    for (int t = 0; t < kMixTracks; ++t)
    {
        duckFromBtn[t]->setToggleState (((d.from >> t) & 1u) != 0, juce::dontSendNotification);
        duckToBtn[t]->setToggleState (((d.to >> t) & 1u) != 0 && ! ((d.from >> t) & 1u), juce::dontSendNotification);
    }
    for (int g = 0; g < kGroups; ++g)
    {
        const bool sus = ((d.suspended >> g) & 1u) != 0;
        duckGroupBtn[g]->setButtonText ((sus ? "!G" : "G") + juce::String (g + 1));   // (suspended: kept in the song, not played - "!")
        duckGroupBtn[g]->setToggleState (((d.groupsNow() >> g) & 1u) != 0, juce::dontSendNotification);
        setTip (duckGroupBtn[g].get(), sus ? juce::String ("GROUP ") + juce::String (g + 1) + " - ITS DUCK IS SUSPENDED\nThe song asks for it, but it can't dip every sound exactly once here (see the note when the song opened). Click: turn it off"
                                           : juce::String ("GROUP ") + juce::String (g + 1) + " DIPS\nThe whole group dips under the triggers - after its effects, lined up with the trigger as heard. Everything in it dips exactly once");
    }
    duckLineUpBtn.setToggleState (d.aligned, juce::dontSendNotification);
    duckDepth.setValue (d.depth);
    duckRelease.setValue (duckReleaseSlider (d.releaseMs));
}

void MixerPage::paintDuck (juce::Graphics& g)
{
    if (duckArea.isEmpty()) return;
    const float px = Theme::px;
    const auto pal = Theme::palFor (*this);
    const auto& d = proc.song.mixer.duck;
    juce::String title = d.on() ? juce::String ("SIDECHAIN DUCK - ON") : juce::String ("SIDECHAIN DUCK - OFF (PICK A TRIGGER AND WHAT DIPS)");
    if (d.suspended != 0)   // (CP18 review s2: a group duck the song holds but can't play exactly once - never hidden)
        for (int gi = 0; gi < kGroups; ++gi) if ((d.suspended >> gi) & 1u) { title += " - GROUP " + juce::String (gi + 1) + "'S DUCK SUSPENDED (!G" + juce::String (gi + 1) + ")"; break; }
    Theme::panelBox (g, duckArea, title, pal);
    PixelFont::drawLeft (g, "TRIGGERS", duckFromLabel, px, pal.ink);
    if (! duckWhyArea.isEmpty() && duckWhy.isNotEmpty())   // (CP18 review s2: why it was refused or suspended, and what to change - word-wrapped)
    {
        auto a = duckWhyArea;
        juce::StringArray words; words.addTokens (duckWhy.replaceCharacter ('\n', ' ').toUpperCase(), " ", "");
        juce::StringArray lines; juce::String cur;
        for (const auto& w : words)   // (by the width the words really take - the label font is narrower than its cells)
        {
            const juce::String next = cur + (cur.isEmpty() ? "" : " ") + w;
            if (cur.isNotEmpty() && PixelFont::labelWidth (next, px) > a.getWidth()) { lines.add (cur); cur = w; }
            else cur = next;
        }
        if (cur.isNotEmpty()) lines.add (cur);
        const int shown = std::min (lines.size(), 3);
        if (lines.size() > 3) lines.set (2, lines[2] + "..");
        const float lh = a.getHeight() / 3.0f;
        for (int i = 0; i < shown; ++i) PixelFont::drawLeft (g, lines[i], a.removeFromTop (lh), px, pc (0xffe0a020));
    }
    PixelFont::drawLeft (g, "DUCKED", duckToLabel, px, pal.ink);
    // the meter: how far down the ducked tracks are right now
    if (! duckMeterArea.isEmpty())
    {
        auto m = duckMeterArea;
        const auto text = m.removeFromLeft (px * 6 * 5 + px * 2);
        PixelFont::drawLeft (g, "NOW", text, px, pal.ink);
        g.setColour (pal.faint.withAlpha (0.35f));
        g.fillRect (m);
        const float f = std::clamp (-duckShownDb / 24.0f, 0.0f, 1.0f);
        g.setColour (pc (0xffe0a020));
        g.fillRect (m.withWidth (m.getWidth() * f));
        Theme::bevel (g, m, true, std::max (1.0f, px * 0.5f), pal);
        PixelFont::drawCentred (g, duckShownDb < -0.05f ? juce::String (duckShownDb, 1) + " DB" : juce::String ("0 DB"), m, px, pal.ink);
    }
}

void MixerPage::setLowEnd (bool on)
{
    lowEndOn = on;
    if (on && duckOn) { duckOn = false; duckBtn.setToggleState (false, juce::dontSendNotification); updateVisibility(); }
    lowEndBtn.setToggleState (on, juce::dontSendNotification);
    if (on) updateLowEnd();
    resized();
    repaint();
}

void MixerPage::updateLowEnd()
{
    auto lines = lowEndAdvice (proc.lowEnd.report());
    bool same = lines.size() == lowEndShown.size();
    for (size_t i = 0; same && i < lines.size(); ++i)
        same = lines[i].level == lowEndShown[i].level && lines[i].title == lowEndShown[i].title && lines[i].detail == lowEndShown[i].detail;
    if (same) return;
    lowEndShown = std::move (lines);
    repaint (lowEndArea.toNearestInt().expanded (2));
}

void MixerPage::paintLowEnd (juce::Graphics& g)
{
    if (lowEndArea.isEmpty()) return;
    const float px = Theme::px;
    const auto pal = Theme::palFor (*this);
    Theme::panelBox (g, lowEndArea, "LOW-END CHECK (THE MASTER, THE LAST FEW SECONDS)", pal);
    auto in = lowEndArea.reduced (px * 3);
    in.removeFromTop (px * 8);
    const float lineH = px * 11;
    const float titleW = px * 6 * 19 + px * 4;
    auto fit = [px] (juce::String t, float w) { const int n = std::max (4, (int) (w / (px * PixelFont::kCellW))); return t.length() > n ? t.substring (0, n - 2) + ".." : t; };
    for (const auto& l : lowEndShown)
    {
        auto row = in.removeFromTop (lineH);
        // the lamp: green fine, amber worth a look, red fix it
        const auto lamp = row.removeFromLeft (lineH).reduced (px * 1.5f);
        g.setColour (l.level == 0 ? pc (0xff35b04a) : l.level == 1 ? pc (0xffe0a020) : pc (0xffe03535));
        g.fillRect (lamp);
        Theme::bevel (g, lamp, true, std::max (1.0f, px * 0.5f));
        row.removeFromLeft (px * 3);
        PixelFont::drawLeft (g, juce::String (l.title), row.removeFromLeft (titleW), px, pal.ink);
        PixelFont::drawLeft (g, fit (juce::String (l.detail), row.getWidth()), row, px, pal.ink);
    }
}

// (v0.94) more than 8 tracks: the strips page shows 8 of them at a time (TRACKS 9-16 / TRACKS 1-8)
bool MixerPage::stripShown (int track) const
{
    const int nt = proc.song.numTracks;
    if (track < 0 || track >= nt) return false;
    if (polar() && stripPage < 2 && stripWidthNow() == 0) return track / 4 == juce::jlimit (0, (nt - 1) / 4, stripBank4);   // (PW.7: 4 WIDE)
    return nt <= 8 || stripPage == 2 || track / 8 == stripPage;   // (MF-002: ALL - every track)
}

juce::Component* MixerPage::stripAt (int i) const { return i >= 0 && i < (int) strips.size() ? strips[(size_t) i].get() : nullptr; }
MiniBar* MixerPage::stripPanBar (int i) const { return i >= 0 && i < (int) strips.size() ? &strips[(size_t) i]->pan : nullptr; }
FaderMeter* MixerPage::stripFader (int i) const { return i >= 0 && i < (int) strips.size() ? &strips[(size_t) i]->fader : nullptr; }
MiniBar* MixerPage::stripSendBar (int i, int sd) const { return i >= 0 && i < (int) strips.size() && sd >= 0 && sd < kSends ? &strips[(size_t) i]->send[sd] : nullptr; }
PixButton* MixerPage::stripMuteKey (int i) const { return i >= 0 && i < (int) strips.size() ? &strips[(size_t) i]->muteBtn : nullptr; }
PixButton* MixerPage::stripGroupKey (int i, int g) const { return i >= 0 && i < (int) strips.size() && g >= 0 && g < kGroups ? &strips[(size_t) i]->groupBtn[g] : nullptr; }
juce::String MixerPage::stripName (int i) const { return i >= 0 && i < (int) strips.size() ? strips[(size_t) i]->nameBtn.getButtonText() : juce::String(); }
void MixerPage::stripNameMenu (int i) { if (i >= 0 && i < (int) strips.size()) strips[(size_t) i]->stripMenu(); }
juce::Rectangle<int> MixerPage::stripPanBounds (int i) const { return i >= 0 && i < (int) strips.size() ? strips[(size_t) i]->pan.getBounds() : juce::Rectangle<int>(); }
juce::Rectangle<int> MixerPage::stripFaderBounds (int i) const { return i >= 0 && i < (int) strips.size() ? strips[(size_t) i]->fader.getBounds() : juce::Rectangle<int>(); }

bool MixerPage::polarStripTabs() const { return modern::appliesTo (*this) && modern::live().polar(); }

void MixerPage::setStripView (int v)
{
    v = juce::jlimit (0, polarStripTabs() ? kGroupsView : 1, v);
    if (proc.song.numTracks <= 8 && v != kGroupsView) v = 0;
    stripPage = v;
    updateVisibility();
    resized();
}

void MixerPage::showGroupsView (bool on)
{
    if (on == groupsViewShown()) return;
    if (on) { stripPageBeforeGroups = stripPage; setStripView (kGroupsView); if (stripPicked < kEqChannelGroup0) pickStrip (kEqChannelGroup0 + groupBank4 * 4); }
    else { setStripView (stripPageBeforeGroups); if (stripPicked >= kEqChannelGroup0 && stripPicked < kEqChannelReturn0) pickStrip (juce::jlimit (0, std::max (0, proc.song.numTracks - 1), proc.editorState.track)); }
    refresh();
    if (onStatus) onStatus (on ? "GROUPS: THE 8 GROUPS, SEND A, SEND B AND THE MASTER - A TRACK'S G1-G8 KEYS (UNDER ITS PAN) SEND IT TO ONE"
                               : "MIXER: THE TRACKS");
}

bool MixerPage::toggleGroupDest (int g, int target)
{
    // (GROUPS view) a group's G keys, as a track's: the lit one again - the master; never itself, never a loop (refused with the reason)
    if (g < 0 || g >= kGroups || target < 0 || target >= kGroups) return false;
    const int dest = proc.song.mixer.group[g].dest == target + 1 ? 0 : target + 1;
    std::string why;
    MixerSettings probe = proc.song.mixer;
    const juce::String who = "GROUP " + juce::String (g + 1);
    if (! mixroute::setGroupDest (probe, g, dest, &why, proc.song.movedGroupSends())) { if (onStatus) onStatus (who + " TO " + juce::String (mixroute::destName (proc.song.mixer, dest)) + ": REFUSED - " + juce::String (why)); return false; }
    { juce::String dw; duckrules::Conflict c; if (duckRefused (probe, dw, &c)) { sayDuck ("NOT MOVED: ", probe, c); refresh(); return false; } }   // (CP18 review s2, rule 1)
    const juce::String what = who + " GOES TO " + juce::String (mixroute::destName (proc.song.mixer, dest));
    proc.history.mixer (what);
    proc.withLock ([&] { mixroute::setGroupDest (proc.song.mixer, g, dest); });
    proc.applyMuteSolo();
    refresh();
    if (onStatus) onStatus (what);
    return true;
}

// (CP15 review s5, proposal B) a return's G keys: into one group (its only output) or, the lit one again, back to the master - never into a group
// that sends back to it, directly or further on (refused with the reason)
void MixerPage::setCompact (bool on)
{
    stripCompact = on; prefs().setValue ("mixerCompactView", on); prefs().saveIfNeeded();
    if (on) { stripFaders = true; setFadersMode (false); if (onStatus) onStatus ("MIXER: COMPACT - INSERTS 1-3 AND ONE KEY FOR 4-8 (FULL: ALL EIGHT)"); }
}
int MixerPage::stripWidthNow() const
{
    if (stripPage == 2) return 2;
    if (stripWidth >= 0) return std::min (stripWidth, 1);
    const auto* top = getTopLevelComponent(); return top != nullptr && top->getWidth() >= 1800 ? 1 : 0;
}
void MixerPage::setStripWidth (int w)
{
    if (w < 2) { stripWidth = w; prefs().setValue ("mixerWidth", w); prefs().saveIfNeeded(); }
    if (groupsViewShown()) { updateVisibility(); resized(); return; }
    if (w == 1) setStripView (stripBank4 / 2); else if (w == 0) { if (stripPage < 2) stripBank4 = stripPage * 2 + (stripBank4 % 2); setStripView (stripBank4 / 2); } else setStripView (2);
}
void MixerPage::stepStripBank (int by)
{
    const bool four = stripWidthNow() == 0;
    if (groupsViewShown()) { groupBank4 = juce::jlimit (0, 1, groupBank4 + by); updateVisibility(); resized(); return; }
    const int nt = std::max (1, proc.song.numTracks), banks = (nt + (four ? 3 : 7)) / (four ? 4 : 8);
    const int now = juce::jlimit (0, banks - 1, (four ? stripBank4 : stripPage) + by);
    stripBank4 = four ? now : now * 2;
    setStripView (four ? now / 2 : now);
}
void MixerPage::pickStrip (int c)
{
    if (c == stripPicked) return;
    stripPicked = c; if (currentPage == Page::Strips) repaint();
    for (auto& st : strips) if (st->isVisible()) st->repaint();
}

void MixerPage::setFadersMode (bool faders)
{
    // (CP16 review s4) the layout only: no effect, routing, automation, modulation, fader or sound changes - the strips lay out again
    stripFaders = faders;
    prefs().setValue ("mixerFadersView", faders); prefs().saveIfNeeded();
    fullBtn.setToggleState (! faders, juce::dontSendNotification);
    fadersBtn.setToggleState (faders, juce::dontSendNotification);
    if (polar()) { fullBtn.setToggleState (! faders && ! stripCompact, juce::dontSendNotification); compactBtn.setToggleState (! faders && stripCompact, juce::dontSendNotification); }
    for (auto& st : strips) { st->resized(); st->refresh(); }
    resized();
    repaint();
    if (onStatus) onStatus (faders ? "MIXER: FADERS - THE INSERT RACK HIDDEN, THE FADERS LONGER (FULL BRINGS IT BACK)" : "MIXER: FULL - EVERY STRIP WITH ITS INSERTS");
}

void MixerPage::setMeterPoint (int pt)
{
    meterPt = juce::jlimit (0, 2, pt);
    proc.player.meterPointsWanted.store (meterPt != 0, std::memory_order_relaxed);
    meterBtn.setButtonText (meterPt == 0 ? "METER: POST" : meterPt == 1 ? "METER: PRE" : "METER: INPUT");
    meterBtn.setToggleState (meterPt != 0, juce::dontSendNotification);
    for (auto& st : strips) st->repaint();
    resized();   // (its short label in a narrow window)
    if (onStatus) onStatus (meterPt == 0 ? juce::String ("METERS: POST FADER - WHAT IS HEARD")
                                         : meterPt == 1 ? juce::String ("METERS: PRE FADER (DIAGNOSTIC) - EACH STRIP BEFORE ITS FADER; THE MASTER: THE OUTPUT")
                                                        : juce::String ("METERS: INPUT (DIAGNOSTIC) - EACH STRIP AS IT COMES IN, BEFORE ITS EQ AND INSERTS; THE MASTER: THE OUTPUT"));
}

bool MixerPage::toggleReturnDest (int r, int target)
{
    if (r < 0 || r >= kReturns || target < 0 || target >= kGroups) return false;
    const int dest = proc.song.mixer.ret[r].dest == target + 1 ? 0 : target + 1;
    std::string why;
    MixerSettings probe = proc.song.mixer;
    const juce::String who = juce::String ("SEND ") + (char) ('A' + r) + "'S RETURN";
    if (! mixroute::setReturnDest (probe, r, dest, &why, proc.song.movedGroupSends())) { if (onStatus) onStatus (who + " TO " + juce::String (mixroute::destName (proc.song.mixer, dest)) + ": REFUSED - " + juce::String (why)); return false; }
    { juce::String dw; duckrules::Conflict c; if (duckRefused (probe, dw, &c)) { sayDuck ("NOT MOVED: ", probe, c); refresh(); return false; } }   // (CP18 review s2, rule 1)
    const juce::String what = who + " GOES TO " + juce::String (mixroute::destName (proc.song.mixer, dest));
    proc.history.mixer (what);
    proc.withLock ([&] { mixroute::setReturnDest (proc.song.mixer, r, dest); });
    proc.applyMuteSolo();
    refresh();
    if (onStatus) onStatus (what + (dest > 0 ? " - ITS ONLY OUTPUT (NOT A COPY); CLICK IT AGAIN FOR THE MASTER" : juce::String()));
    return true;
}

void MixerPage::groupSendPreToggle (int g, int sd)
{
    if (g < 0 || g >= kGroups || sd < 0 || sd >= kSends) return;
    // (CP16 review s7: the send's right-click is a menu now - this is its PRE / POST item)
    const bool on = ! proc.song.mixer.group[g].sendPre[sd];
    edit ("GROUP " + juce::String (g + 1) + " SEND " + juce::String::charToString ((juce::juce_wchar) ('A' + sd)) + (on ? " PRE-FADER" : " POST-FADER"), false,
          [g, sd, on] (MixerSettings& m) { m.group[g].sendPre[sd] = on; });
}

void MixerPage::renameGroupStrip (int g, const juce::String& name)
{
    if (g < 0 || g >= kGroups) return;
    const auto nm = name.trim().toUpperCase().substring (0, 24).toStdString();
    if (nm == proc.song.mixer.group[g].name) { refresh(); return; }
    edit ("GROUP " + juce::String (g + 1) + " NAME", false, [g, nm] (MixerSettings& m) { m.group[g].name = nm; });
    if (onStatus) onStatus ("GROUP " + juce::String (g + 1) + (nm.empty() ? juce::String (": ITS NAME REMOVED") : " IS NOW \"" + juce::String (nm) + "\""));
}

// (PW.7) the approved mixer: its name; the toolbar - how many channels and which, the page's own checks, COMPACT / FULL / FADERS; the picked
// channel with its EQ, FX and MODULATE; the strips
void MixerPage::layoutStripsPolar (juce::Rectangle<int> r)
{
    namespace P = modern::polar;
    const auto& T = modern::live(); const int s3 = T.si (3);
    r = r.withTrimmedLeft (T.si (2)).withTrimmedRight (T.si (2)).withTrimmedTop (T.si (2));
    auto w = [&] (const PixButton& b, float css = 12) { return P::keyW (T, b.getButtonText(), css); };
    auto top = r.removeFromTop (T.si (29)); r.removeFromTop (T.si (8));
    closeBtn.setBounds (top.removeFromRight (w (closeBtn, 13))); top.removeFromRight (s3); titleArea = top.toFloat();
    auto bar = r.removeFromTop (T.si (39)); r.removeFromTop (T.si (4));
    toolBox = bar.toFloat(); bar = bar.reduced (T.si (6));
    for (auto& k : widthKey) if (k.isVisible()) { k.setBounds (bar.removeFromLeft (w (k))); bar.removeFromLeft (s3); }
    bar.removeFromLeft (s3); bankPrev.setBounds (bar.removeFromLeft (T.si (31))); bankArea = bar.removeFromLeft (T.si (50)).toFloat(); bankNext.setBounds (bar.removeFromLeft (T.si (31)));
    for (auto* b : { &fadersBtn, &fullBtn, &compactBtn }) { b->setBounds (bar.removeFromRight (w (*b))); bar.removeFromRight (s3); b->getProperties().remove ("prvShort"); }
    bar.removeFromRight (T.si (14));
    const juce::String mp = meterPt == 0 ? "POST" : meterPt == 1 ? "PRE" : "INPUT"; meterBtn.setButtonText ("METER: " + mp);
    for (auto* b : { &resetAllBtn, &meterBtn, &lowEndBtn, &duckBtn }) { b->getProperties().remove ("prvShort"); b->setBounds (bar.removeFromRight (std::min (bar.getWidth(), w (*b)))); bar.removeFromRight (s3); }
    auto pick = r.removeFromTop (T.si (34)); r.removeFromTop (T.si (4));
    pickArea = pick.withTrimmedLeft (T.si (2)).toFloat(); pick = pick.reduced (T.si (2), T.si (3));
    pickMod.setButtonText (dockBelow ? "HIDE MODULATION" : "MODULATE"); pickMod.setToggleState (dockBelow, juce::dontSendNotification);
    for (auto* b : { &pickMod, &pickFx, &pickEq }) { b->setBounds (pick.removeFromRight (std::max (T.si (32), w (*b, 13)))); pick.removeFromRight (T.si (4)); }
    layoutStrips (r);
}

// (PW.8 A) one reckoning for every strip on show: the design's rows (29 down to 20 in a shorter window), the fader what is left. Nothing in a
// strip enters into it. Where even the smallest rows leave the fader under 148, the strips keep that height and scroll together
void MixerPage::planStrips (int room)
{
    const auto& T = modern::live(); const int g = T.si (3);
    plan.racks = ! stripFaders; plan.slots = compactMode() ? 3 : kChannelInserts; plan.tag = T.si (14);
    auto fixed = [&] (int row)
    {
        plan.row = row; plan.db = row; plan.head = juce::roundToInt ((float) row * 2.1f); plan.groupKey = juce::roundToInt ((float) row * 0.83f);
        int h = T.si (5) * 2 + T.si (3) + plan.head + g + plan.tag + g + (row + g) + row + g;
        if (plan.racks) h += (1 + plan.slots + (plan.slots < kChannelInserts ? 1 : 0) + kSends + 1) * (row + g) + T.si (13) + T.si (2) + 2 * (plan.groupKey + T.si (2));
        return h;
    };
    const auto* top = getTopLevelComponent(); const int least = T.si (20), want = T.si (172);
    int row = juce::jlimit (least, T.si (29), juce::roundToInt ((float) (top != nullptr ? top->getHeight() : getHeight()) * 0.026f));   // (as the design: from the window's height)
    while (row > least && fixed (row) + want > room) --row;
    plan.height = std::max (room, fixed (row) + T.si (148));
}
int MixerPage::stripScroll() const { return deck != nullptr ? deck->scroll() : 0; }

void MixerPage::scrollStrips (int y) { deck->scrollTo (y); }
juce::Rectangle<float> MixerPage::stripSpacer (int i) const { return i >= 0 && i < (int) strips.size() ? strips[(size_t) i]->spacerArea : juce::Rectangle<float>(); }
juce::Rectangle<float> MixerPage::stripDestWords (int i) const { return i >= 0 && i < (int) strips.size() ? strips[(size_t) i]->destArea : juce::Rectangle<float>(); }
juce::Component& MixerPage::stripWindow() const { return *deck; }

void MixerPage::openSlotChooser (int slot)
{
    if (slotChooser == nullptr)
    {
        slotChooser = std::make_unique<SlotChooser> (proc);
        slotChooser->onClick = [this] (int s, bool shift) { clickInsert (s, shift); };
        slotChooser->onMenu = [this] (int s) { slotMenu (s); };
        slotChooser->onRemove = [this] (int s) { for (auto& m : slotMenuItems (s)) if (m.name.startsWith ("REMOVE")) { m.action(); break; } };
    }
    auto* top = getTopLevelComponent(); slotChooser->open (top != nullptr ? *top : *this, slot, slotOwner (slot).toUpperCase());
}

void MixerPage::layoutStrips (juce::Rectangle<int> r)
{
    const float px = Theme::px;
    if (lowEndOn)
    {
        // the LOW-END CHECK under the strips: a title and four lines
        const int lineH = (int) (px * 11), titleH = (int) (px * 10);
        lowEndArea = r.removeFromBottom (titleH + lineH * 4 + (int) (px * 6)).toFloat();
        r.removeFromBottom ((int) (px * 2));
    }
    else lowEndArea = {};
    if (duckOn)
    {
        // the DUCK panel under the strips: its title, TRIGGERS, DUCKED, then DEPTH, RELEASE and the rest
        const int lineH = (int) (px * 11), titleH = (int) (px * 10), g2 = (int) std::max (2.0f, px * 1.5f);
        const int whyH = duckWhy.isEmpty() ? 0 : (lineH + g2) * 3;   // (CP18 review s2: a refusal or suspension said in full, three lines)
        duckArea = r.removeFromBottom (titleH + (lineH + g2) * 3 + whyH + (int) (px * 6)).toFloat();
        r.removeFromBottom ((int) (px * 2));
        auto in = duckArea.toNearestInt().reduced ((int) (px * 3));
        in.removeFromTop (titleH);
        const int labelW = (int) (px * 6 * 9 + px * 4);
        const int nt = std::clamp (proc.song.numTracks, 1, kMixTracks);
        const int sep = g2 * 4;   // (CP18 review s2: the groups after the tracks in the DUCKED row, a little apart)
        const int bw = std::min ((int) (px * 6 * 3 + px * 6), (in.getWidth() - labelW - g2 * (nt + kGroups) - sep) / (nt + kGroups));
        for (int row = 0; row < 2; ++row)
        {
            auto line = in.removeFromTop (lineH);
            in.removeFromTop (g2);
            (row == 0 ? duckFromLabel : duckToLabel) = line.removeFromLeft (labelW).toFloat();
            for (int t = 0; t < nt; ++t) { (row == 0 ? duckFromBtn : duckToBtn)[t]->setBounds (line.removeFromLeft (bw)); line.removeFromLeft (g2); }
            if (row == 1) { line.removeFromLeft (sep); for (int g = 0; g < kGroups; ++g) { duckGroupBtn[g]->setBounds (line.removeFromLeft (bw)); line.removeFromLeft (g2); } }
        }
        auto line = in.removeFromTop (lineH);
        auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
        duckClearBtn.setBounds (line.removeFromRight (charsW (5))); line.removeFromRight (g2);
        duckOthersBtn.setBounds (line.removeFromRight (charsW (14))); line.removeFromRight (g2);
        duckLineUpBtn.setBounds (line.removeFromRight (charsW (8))); line.removeFromRight (g2 * 3);
        duckWhyArea = whyH > 0 ? in.removeFromBottom (whyH).toFloat() : juce::Rectangle<float> {};
        const int w = std::max (10, (line.getWidth() - g2 * 4) / 3);
        duckDepth.setBounds (line.removeFromLeft (w)); line.removeFromLeft (g2 * 2);
        duckRelease.setBounds (line.removeFromLeft (w)); line.removeFromLeft (g2 * 2);
        duckMeterArea = line.toFloat();
    }
    else duckArea = {};
    const int gap = (int) std::max (2.0f, px);
    std::vector<MixStrip*> shown;
    // (left to right: the tracks or the groups, then the returns, then the master)
    for (auto& s : strips) if (s->isVisible() && (s->kind == MixStrip::Kind::Track || s->kind == MixStrip::Kind::Group)) shown.push_back (s.get());
    for (auto& s : strips) if (s->isVisible() && (s->kind == MixStrip::Kind::Return || s->kind == MixStrip::Kind::Master)) shown.push_back (s.get());
    if (shown.empty()) return;
    if (polar())
    {
        planStrips (r.getHeight());
        deck->show (r, plan.height, true);
        const float g5 = modern::live().s (5), ww = ((float) deck->stripsWidth() - g5 * (float) (shown.size() - 1)) / (float) shown.size(); float xx = 0;
        for (auto* s : shown) { s->setBounds (juce::roundToInt (xx), -deck->scroll(), juce::roundToInt (xx + ww) - juce::roundToInt (xx), plan.height); s->resized(); xx += ww + g5; }
        return;
    }
    deck->show (getLocalBounds(), 0, false);
    // a little space between the tracks (or groups), the returns and the master
    const int groups = 2;
    const int n = (int) shown.size();
    const int w = (r.getWidth() - gap * (n - 1) - gap * 3 * groups) / n;
    int x = r.getX();
    for (auto* s : shown)
    {
        if (s->kind == MixStrip::Kind::Return && s->index == 0) x += gap * 3;   // before the returns
        if (s->kind == MixStrip::Kind::Master) x += gap * 3;
        s->setBounds (x, r.getY(), w, r.getHeight());
        x += w + gap;
    }
}

int MixerPage::eqDockTarget() const
{
    if (currentPage != Page::Channel) return -1;
    return chInstrument >= 0 ? (chInstrument < kMixInstruments ? kModEqInstBase + chInstrument : -1) : kModEqBase + chTrack;
}

// (PW.7) the approved EQ page: the graph across a module, the point's keys over the picked point's three dials
void MixerPage::layoutEqPolar (juce::Rectangle<int> r)
{
    namespace P = modern::polar;
    const auto& T = modern::live(); const int s3 = T.si (3);
    chInsertsBox = {}; chSendsBox = {}; chMacroBox = {}; chAutoBox = {}; ptInfoArea = {};
    bandBox = r.toFloat();
    auto in = r.withTrimmedTop (T.si (33)).reduced (T.si (9), 0).withTrimmedBottom (T.si (6));
    const float dial = juce::jlimit (44.0f, P::dialMax(), (float) (in.getHeight() - T.si (150)) / T.scale - 60.0f);
    auto low = in.removeFromBottom ((int) P::cellH (dial, T)); in.removeFromBottom (T.si (3));
    auto keys = in.removeFromBottom (T.si (27)); in.removeFromBottom (T.si (6));
    eqGraph.setBounds (in);
    auto w = [&] (PixButton& b) { return P::keyW (T, b.getButtonText(), 12); };
    ptType.setBounds (keys.removeFromLeft (T.si (110))); keys.removeFromLeft (s3); ptOn.setBounds (keys.removeFromLeft (T.si (42))); keys.removeFromLeft (s3); ptRemove.setBounds (keys.removeFromLeft (w (ptRemove)));
    for (auto* b : { &eqSpecBtn, &eqFlatBtn, &eqPresetBtn, &eqABMenuBtn }) { b->setBounds (keys.removeFromRight (w (*b))); keys.removeFromRight (s3); }
    eqBBtn.setBounds (keys.removeFromRight (T.si (28))); keys.removeFromRight (s3); eqABtn.setBounds (keys.removeFromRight (T.si (28))); keys.removeFromRight (s3); eqBypassBtn.setBounds (keys.removeFromRight (w (eqBypassBtn)));
    const int cw = low.getWidth() / 3;
    for (int c = 0; c < 3; ++c) { eqDial[c].dialLimit = dial; eqDial[c].setBounds (low.getX() + cw * c, low.getY(), cw, low.getHeight()); }
}

void MixerPage::layoutChannel (juce::Rectangle<int> r)
{
    if (polar() && eqOnlyPage()) { layoutEqPolar (r); return; }
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    const int titleH = (int) (px * 10);
    // (PG-021) beside the panels the page is narrower: the keys keep their height and type, only their spare width goes
    const bool inset = insetInWindow();
    const float cw = inset ? 0.72f : 1.0f;
    auto charsW = [px, cw] (int chars) { return (int) (px * 6 * chars * cw + px * 4); };

    // (Test Build 4, PG-022) the EQ page: the EQ and its spectrum use the whole page - nothing beside them
    if (eqOnlyPage()) { chInsertsBox = {}; chSendsBox = {}; chMacroBox = {}; chAutoBox = {}; }
    else
    {
    // right column: inserts, sends, fader
    auto right = r.removeFromRight (inset ? std::min (charsW (30), std::max (r.getWidth() / 3, charsW (26)))
                                          : std::min (charsW (30), r.getWidth() / 3));
    r.removeFromRight (gap * 2);
    // (mixer stage 6) 8 inserts on a track's page, 4 on an instrument's: one column where they fit with everything under them, else two
    // columns of half as many rows (every slot still a full key)
    {
        const int rows = chInstrument >= 0 ? kInstInserts : kChannelInserts;
        const int under = chInstrument >= 0 ? (titleH + (int) (px * 11) * 7 + gap * 4) + (titleH + (rowH + gap) * kInstMacros + gap * 2) + (titleH + (rowH + gap) * 2 + gap * 2) + gap * 6
                                            : (titleH + (rowH + gap) * 3 + gap * 2) + (titleH + (rowH + gap) * 2 + gap * 2) + gap * 4;
        const int fit = (right.getHeight() - under - titleH - gap * 2) / (rowH + gap);
        chInsertCols = fit >= rows ? 1 : 2;
        const int perCol = (rows + chInsertCols - 1) / chInsertCols;
        chInsertsBox = right.removeFromTop (titleH + (rowH + gap) * perCol + gap * 2).toFloat();
        auto in = chInsertsBox.toNearestInt().reduced (gap);
        in.removeFromTop (titleH);
        const int colW = chInsertCols == 1 ? in.getWidth() : (in.getWidth() - gap) / 2;
        for (int k = 0; k < kChannelInserts; ++k)
        {
            const int col = k / perCol, row = k % perCol;
            chInsert[k].setBounds (in.getX() + col * (colW + gap), in.getY() + row * (rowH + gap), colW, rowH);
        }
    }
    right.removeFromTop (gap * 2);
    if (chInstrument >= 0)
    {
        // (an instrument's own page: what happens in which order, under its effects)
        chSendsBox = right.removeFromTop (std::min (right.getHeight(), titleH + (int) (px * 11) * 7 + gap * 4)).toFloat();
        chAutoBox = {};
    }
    else chSendsBox = right.removeFromTop (titleH + (rowH + gap) * 3 + gap * 2).toFloat();
    {
        auto in = chSendsBox.toNearestInt().reduced (gap);
        in.removeFromTop (titleH);
        for (int s = 0; s < kSends; ++s)
        {
            auto row = in.removeFromTop (rowH); in.removeFromTop (gap);
            chPre[s].setBounds (row.removeFromRight (charsW (3)));
            row.removeFromRight (gap);
            chSend[s].setBounds (row);
        }
        chFader.setBounds (in.removeFromTop (rowH));
    }
    right.removeFromTop (gap * 2);
    chMacroBox = {};
    if (chInstrument >= 0)
    {
        chMacroBox = right.removeFromTop (std::min (right.getHeight(), titleH + (rowH + gap) * kInstMacros + gap * 2)).toFloat();
        auto in = chMacroBox.toNearestInt().reduced (gap);
        in.removeFromTop (titleH);
        for (int k = 0; k < kInstMacros; ++k)
        {
            auto row = in.removeFromTop (rowH); in.removeFromTop (gap);
            macroBtn[k]->setBounds (row.removeFromRight (charsW (10))); row.removeFromRight (gap);
            macroBar[k]->setBounds (row);
        }
        right.removeFromTop (gap * 2);
    }
    chAutoBox = right.removeFromTop (titleH + (rowH + gap) * 2 + gap * 2).toFloat();
    {
        auto in = chAutoBox.toNearestInt().reduced (gap);
        in.removeFromTop (titleH);
        auto ra = in.removeFromTop (rowH); in.removeFromTop (gap);
        chClearA.setBounds (ra.removeFromRight (charsW (5))); chAutoA = ra.toFloat();
        auto rb = in.removeFromTop (rowH);
        chClearB.setBounds (rb.removeFromRight (charsW (5))); chAutoB = rb.toFloat();
    }
    }

    // left: the graph on top, the selected point's controls under it
    // (PG-021: where the point's keys and the whole EQ's keys don't fit in one row, EQ FLAT and SPECTRUM get a row of their own)
    const int pointKeysW = charsW (10) + charsW (3) + charsW (12) + gap * 2, eqKeysW = charsW (8) + charsW (7) + gap;
    const int abKeysW = charsW (6) + charsW (2) * 2 + charsW (5) + charsW (7) + gap * 4;   // (item 40: BYPASS, A, B, A / B, PRESETS)
    const bool splitKeys = r.getWidth() - gap * 2 < pointKeysW + abKeysW + eqKeysW + gap * 6;
    const int bandsH = titleH + (rowH + gap) * (splitKeys ? 3 : 2) + gap * (splitKeys ? 4 : 3);
    auto graph = r.removeFromTop (std::max (rowH * 3, r.getHeight() - bandsH - gap * 2));
    eqGraph.setBounds (graph);
    r.removeFromTop (gap * 2);
    bandBox = r.removeFromTop (bandsH).toFloat();
    auto in = bandBox.toNearestInt().reduced (gap);
    in.removeFromTop (titleH);
    {
        // its type, on / off, remove; the whole EQ: flat, the spectrum
        auto row = in.removeFromTop (rowH); in.removeFromTop (gap * 2);
        ptType.setBounds (row.removeFromLeft (charsW (10))); row.removeFromLeft (gap);
        ptOn.setBounds (row.removeFromLeft (charsW (3))); row.removeFromLeft (gap);
        ptRemove.setBounds (row.removeFromLeft (charsW (12)));
        auto abKeys = [&] (juce::Rectangle<int>& rw)
        {
            eqBypassBtn.setBounds (rw.removeFromLeft (charsW (6))); rw.removeFromLeft (gap);
            eqABtn.setBounds (rw.removeFromLeft (charsW (2))); rw.removeFromLeft (gap / 2);
            eqBBtn.setBounds (rw.removeFromLeft (charsW (2))); rw.removeFromLeft (gap);
            eqABMenuBtn.setBounds (rw.removeFromLeft (charsW (5))); rw.removeFromLeft (gap);
            eqPresetBtn.setBounds (rw.removeFromLeft (charsW (7)));
        };
        if (! splitKeys)
        {
            eqSpecBtn.setBounds (row.removeFromRight (charsW (8))); row.removeFromRight (gap);
            eqFlatBtn.setBounds (row.removeFromRight (charsW (7)));
            row.removeFromLeft (gap * 3);
            abKeys (row);
        }
        ptInfoArea = {};
    }
    {
        auto row = in.removeFromTop (rowH);
        const int w = (row.getWidth() - gap * 4) / 3;
        ptFreq.setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap * 2);
        ptGain.setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap * 2);
        ptQ.setBounds (row);
    }
    if (splitKeys)
    {
        in.removeFromTop (gap * 2);
        auto row = in.removeFromTop (rowH);
        eqFlatBtn.setBounds (row.removeFromLeft (charsW (7))); row.removeFromLeft (gap);
        eqSpecBtn.setBounds (row.removeFromLeft (charsW (8))); row.removeFromLeft (gap * 2);
        eqBypassBtn.setBounds (row.removeFromLeft (charsW (6))); row.removeFromLeft (gap);
        eqABtn.setBounds (row.removeFromLeft (charsW (2))); row.removeFromLeft (gap / 2);
        eqBBtn.setBounds (row.removeFromLeft (charsW (2))); row.removeFromLeft (gap);
        eqABMenuBtn.setBounds (row.removeFromLeft (charsW (5))); row.removeFromLeft (gap);
        eqPresetBtn.setBounds (row.removeFromLeft (charsW (7)));
    }
}

float MixerPage::fxDialUnits = 12.0f;   // (Test Build 6, WP4 / D4 option B - superseded by Production Workflow D1, 20 Dec 2026: kept as the
                                        // historical size, and for the GA_FXDIAL study shots; the layout uses kFxDialMin..kFxDialMax)
void MixerPage::setFxModsExpanded (bool on)
{
    if (on == fxModsExpanded) return;
    fxModsExpanded = on;
    resized();
    if (onStatus) onStatus (fxModsExpandedNow ? "MODULATION ON THE WHOLE FX PAGE - " + fxBackBtn.getButtonText() + " (ABOVE) BRINGS THE EFFECT'S KNOBS BACK"
                          : on ? juce::String ("THE MODULATION FITS BESIDE THE EFFECT'S KNOBS HERE") : juce::String ("THE EFFECT'S KNOBS AND ITS MODULATION"));
}

void MixerPage::layoutModsExpanded (juce::Rectangle<int> page)
{
    // (Production Workflow item 1, owner option B, PW CP2 review) where the modulation section can't show all of the modulator's controls
    // beside / under the effect's knobs, EXPAND (or a click on a tab / ADD there) gives it the whole FX workspace: the effect's knobs
    // step aside - their values untouched - and "< <EFFECT> CONTROLS" in the description row brings them back. Where both fit, both
    // are shown and nothing expands. The tab and the effect stay as they were.
    fxModsExpandedNow = false;
    fxBackBtn.setVisible (false);
    if (! fxModsExpanded || ! devMods->isVisible()) return;
    if (devMods->collapsed()) { fxModsExpanded = false; return; }   // (folding the section is a way back too)
    devMods->resized();
    if (devMods->fullyShown()) return;                               // (everything fits together: no need)
    for (int i = 0; i < kFxParams; ++i) { param[i]->setBounds ({}); paramToggle[i]->setBounds ({}); }
    lfoShape->setBounds ({});
    grMeterArea = {}; fxKnobGrid = {};
    devMods->setDialCap (DeviceModPanel::kModDialMax);
    devMods->setBounds (page.withHeight (std::min (page.getHeight(), std::max (devMods->preferredHeight(), devMods->heightFor (page.getWidth())))));
    fxModsExpandedNow = true;
    // the way back, in the description row: "< FILTER CONTROLS"
    const float px = Theme::px;
    const juce::String name = juce::String (fxName (proc.song.mixer.slot (fxSlot).type));
    fxBackBtn.setButtonText ("< " + name + " CONTROLS");
    const int w = std::min ((int) fxInfoArea.getWidth() * 2 / 3, (int) (px * 5.2f * (float) (name.length() + 11) + px * 8));
    auto info = fxInfoArea.toNearestInt();
    fxBackBtn.setBounds (info.removeFromRight (w));
    fxInfoArea = info.withTrimmedRight ((int) std::max (2.0f, px * 1.5f) * 2).toFloat();
    fxBackBtn.setVisible (true);
    fxBackBtn.toFront (false);
}

bool MixerPage::fxDialFixed = false;    // (before / after shots only: true lays effects out as D4-B did - never set by the app)

bool MixerPage::polar() const { return modern::appliesTo (*this) && modern::live().polar(); }

juce::String MixerPage::polarTitle (juce::String& after) const
{
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 "), dash = juce::String::fromUTF8 (" \xe2\x80\x94 ");
    auto ins = [&] (int i) { return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + dot + juce::String (proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, i)].name).toUpperCase(); };
    if (currentPage == Page::Effect)
    {
        const auto& s = proc.song.mixer.slot (fxSlot);
        if (pickingEffect || browsingPlugins) { after = slotOwner (fxSlot).toUpperCase(); return "LOAD EFFECT" + dot + "INSERT " + juce::String (insertOfSlot (fxSlot) + 1); }
        after = browsingPlugins ? juce::String ("DOUBLE-CLICK A PLUG-IN TO LOAD IT") : s.type == FxType::Plugin ? juce::String ("AU/VST EFFECT") : s.type == FxType::None ? juce::String ("EMPTY") : juce::String (effectInfo (s.type));
        return (isInstrumentSlot (fxSlot) ? ins (instrumentOfSlot (fxSlot)) : slotOwner (fxSlot).toUpperCase()) + dash + "INSERT " + juce::String (insertOfSlot (fxSlot) + 1);
    }
    if (currentPage == Page::Channel)
    {
        if (chInstrument >= 0) return ins (chInstrument) + dash + (eqOnlyPage() ? "EQ" : "EQ AND EFFECTS");
        return "CHANNEL EQ" + dot + juce::String (proc.song.mixer.eqChannelName (chTrack)).toUpperCase();
    }
    return pageTitle();
}

void MixerPage::layoutHeadPolar (juce::Rectangle<int>& r)
{
    namespace P = modern::polar;
    const auto& T = modern::live(); const int s3 = T.si (3);
    r = getLocalBounds().withTrimmedLeft (T.si (2)).withTrimmedRight (T.si (2)).withTrimmedTop (T.si (2));
    auto top = r.removeFromTop (T.si (29)); r.removeFromTop (T.si (8));
    auto put = [&] (PixButton& b, int least = 0) { b.setBounds (top.removeFromRight (std::max (least, P::keyW (T, b.getButtonText())))); top.removeFromRight (s3); };
    if (! insetInWindow()) { put (closeBtn); put (backBtn); top.removeFromRight (s3); }
    if (currentPage == Page::Effect && (pickingEffect || browsingPlugins)) put (pickCancelBtn);
    nextBtn.setBounds (top.removeFromRight (T.si (26))); top.removeFromRight (s3); prevBtn.setBounds (top.removeFromRight (T.si (26))); top.removeFromRight (s3 * 3);
    if (currentPage == Page::Effect)
    {
        if (pickingEffect || browsingPlugins) { for (auto* b : { &defaultsBtn, &bypassBtn, &pluginBtn, &presetBtn, &effectBtn }) b->setBounds ({}); nextBtn.setBounds ({}); prevBtn.setBounds ({}); titleArea = top.toFloat(); return; }
        put (defaultsBtn); put (bypassBtn); put (presetBtn); top.removeFromRight (s3 * 2);   // (PW.8 D: no EFFECT or PLUG-IN key - the slots do it)
    }
    titleArea = top.toFloat();
}

// (PW.7) the approved insert page: the slots across the top, the effect's dials in modules (what shapes the sound; what moves it and how much of
// it is heard), and - complete, though the mock-up leaves them out - LEARN, the MACROs and the SIGNAL PATH on one line at the foot
void MixerPage::layoutEffectPolar (juce::Rectangle<int> r)
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    const int gap = T.si (6), s3 = T.si (3), kh = T.si (27);
    const float px = Theme::px;
    fxKnobGrid = {}; grMeterArea = {}; fxModules.clear(); fxInfoArea = learnInfoArea = pluginInfoArea = {}; chMacroBox = sigPathArea = {}; fxModsBeside = false;
    fxModsExpandedNow = false; fxBackBtn.setVisible (false);
    const auto& s = proc.song.mixer.slot (fxSlot);
    auto wide = [&] (PixButton& b, float size = 12) { return P::keyW (T, b.getButtonText(), size); };
    if (pickingEffect || browsingPlugins) for (auto& b : fxTabBtn) b.setBounds ({});
    else if (const int nt = tabCount(); nt > 0)
    {
        // (PW.8 D) the owner's slots - an instrument's four, a mixer channel's eight - on every insert page: the effect is picked, loaded and managed here
        auto tabs = r.removeFromTop (T.si (37)); r.removeFromTop (gap);
        const int tw = (tabs.getWidth() - s3 * (nt - 1)) / nt;
        for (int k = 0; k < nt; ++k) { fxTabBtn[k].getProperties().set ("prvTextH", P::css (nt > 4 ? 13.0f : 15.0f)); fxTabBtn[k].setBounds (k == nt - 1 ? tabs : tabs.removeFromLeft (tw)); tabs.removeFromLeft (s3); }
    }
    if (pickingEffect || browsingPlugins)
    {
        auto kinds = r.removeFromTop (T.si (32)); r.removeFromTop (T.si (7));
        P::shareKeys (kinds, T, { &fxKind[0], &fxKind[1] });
        fxTiles.setBounds (r.expanded (T.si (2), 0).withBottom (getHeight()));
    }
    if (browsingPlugins)
    {
        auto bottom = r.removeFromBottom (kh); r.removeFromBottom (gap);
        rescanBtn.setBounds (bottom.removeFromLeft (wide (rescanBtn))); bottom.removeFromLeft (gap);
        listCloseBtn.setBounds ({});
        listStatusArea = bottom.toFloat();
        pluginSearch.setBounds (r.removeFromTop (PluginSearchBar::polarHeight())); r.removeFromTop (gap);
        pluginList.setBounds (PluginSearchBar::polarList (r));
        return;
    }
    if (s.type != FxType::None || fxView())   // (an empty mixer insert: nothing to put on that line)
    {
        auto foot = r.removeFromBottom (T.si (25)); r.removeFromBottom (gap);
        if (fxView() && sigOpen) { sigPathArea = r.removeFromBottom (T.si (25)).toFloat(); r.removeFromBottom (gap); }
        if (fxView())
        {
            sigPathBtn.setButtonText (juce::String::fromUTF8 (sigOpen ? "SIGNAL PATH \xe2\x96\xbe" : "SIGNAL PATH \xe2\x96\xb8"));
            sigPathBtn.setBounds (foot.removeFromRight (wide (sigPathBtn))); foot.removeFromRight (gap);
        }
        learnTrackBox.setBounds (foot.removeFromLeft (std::min (T.si (118), learnTrackBox.preferredWidth (px)))); foot.removeFromLeft (s3);
        for (auto* b : { &learnABtn, &learnBBtn, &modulateBtn }) { b->setBounds (foot.removeFromLeft (wide (*b))); foot.removeFromLeft (s3); }
        if (fxView())
        {
            const int room = foot.getWidth(), mac = std::min (T.si (168), (room - T.si (90)) / kInstMacros - s3);
            auto m = foot.removeFromRight ((mac + s3) * kInstMacros);
            for (int k = 0; k < kInstMacros; ++k)
            {
                auto cell = m.removeFromLeft (mac); m.removeFromLeft (s3);
                macroBtn[k]->setBounds (cell.removeFromLeft (std::min (cell.getWidth() * 42 / 100, wide (*macroBtn[k], 11)))); cell.removeFromLeft (T.si (2));
                macroBar[k]->setBounds (cell);
            }
        }
        learnInfoArea = foot.toFloat().withTrimmedLeft (T.s (6));
    }
    if (s.type == FxType::None) { fxInfoArea = r.toFloat(); return; }   // (an empty one: the panel says how to fill it)
    if (s.type == FxType::Plugin)
    {
        editPluginBtn.setBounds ({}); expandBtn.setBounds ({});
        auto key = [&] (PixButton& b) { b.setBounds (r.getRight() - T.si (9) - wide (b, 13), r.getY() + T.si (9), wide (b, 13), T.si (28)); };
        editorArea.setBounds (r);
        auto& win = detachBtn.isVisible() ? detachBtn : editPluginBtn; key (win);
        paramList.extraKeyW = win.isVisible() ? (float) win.getWidth() / T.scale + 5.0f : 0.0f;
        paramList.setBounds (r); paramList.resized(); paramList.setTarget (fxSlot); paramList.toFront (false); win.toFront (false);
        return;
    }
    // ---- a built-in effect
    const auto page = r;
    const auto& ps = fxParams (s.type);
    const int n = std::min ((int) ps.size(), kFxParams);
    if (devMods->isVisible())
    {
        // the TB6 section (SONG MODULATORS), or a TREMOLO's GATE steps: under the dials, with the room it needs
        auto below = r.removeFromBottom (juce::jlimit (devMods->minimumHeight(), std::max (devMods->minimumHeight(), r.getHeight() * 58 / 100), devMods->heightFor (r.getWidth()))); r.removeFromBottom (gap);
        devMods->setDialCap (DeviceModPanel::kModDialMax);
        devMods->setBounds (below);
    }
    const bool morph = s.type == FxType::Morph && lfoShape->isVisible();
    // which module a control is in: what moves the sound by itself (LFO, ENV, RATE, DEPTH, SPEED ...) with MIX last, as the design has them; the rest
    std::vector<int> group[2];
    auto moves = [&] (int i) { const juce::String nm (ps[(size_t) i].name); for (auto* w : { "LFO", "ENV", "RATE", "DEPTH", "SPEED", "SYNC", "SWING", "GATE", "ATTACK", "RELEASE", "HOLD" }) if (nm.contains (w)) return true; return false; };
    int movers = 0, shown = 0;
    for (int i = 0; i < n; ++i) if (! ps[(size_t) i].hidden && ! (morph && i == kMorphLfoShape)) { ++shown; movers += moves (i) ? 1 : 0; }
    const bool two = shown >= 5 && movers >= 2 && movers <= shown - 2;
    int mix = -1;
    for (int i = 0; i < n; ++i)
    {
        if (ps[(size_t) i].hidden || (morph && i == kMorphLfoShape)) continue;
        if (two && juce::String (ps[(size_t) i].name) == "MIX") { mix = i; continue; }
        group[two && moves (i) ? 1 : 0].push_back (i);
    }
    if (mix >= 0) group[1].push_back (mix);
    const bool comp = s.type == FxType::Compressor;
    std::vector<P::ModuleSpec> specs;
    for (int k = 0; k < (two ? 2 : 1); ++k) { P::ModuleSpec m; m.cells = (int) group[k].size() + (comp && k == 0 ? 1 : 0); specs.push_back (m); }
    if (morph && two) { specs[1].graph = T.s (84); specs[1].graphUnits = 2.6f; }
    auto plan = P::planModules (r.toFloat(), specs, T, (float) gap);
    if (isInstrumentSlot (fxSlot))
    {
        // the instrument's own spectrum over the dials, where they needn't shrink for it (its module says whose it is)
        auto with = specs; with[0].graph = T.s (72); with[0].graphUnits = 3.0f;
        const auto p2 = P::planModules (r.toFloat(), with, T, (float) gap);
        if (p2.fits && p2.dial >= plan.dial - 0.1f) plan = p2;
    }
    fxDialNow = juce::jlimit (kFxDialMin, kFxDialMax, plan.dial * T.scale / px);
    fxLayoutTier = "polar dial " + juce::String (plan.dial, 1) + (plan.fits ? "" : " (no room)");
    for (int k = 0; k < (int) specs.size(); ++k)
    {
        const auto& at = plan.at[(size_t) k];
        fxModules.push_back ({ at.box, k == 0 ? at.graph : juce::Rectangle<float>(), k == 0 ? juce::String (fxName (s.type)).toUpperCase() : juce::String ("MOVEMENT") });
        fxKnobGrid = fxKnobGrid.isEmpty() ? at.box.toNearestInt() : fxKnobGrid.getUnion (at.box.toNearestInt());
        if (k == 1 && morph) lfoShape->setBounds (at.graph.toNearestInt());
        size_t c = 0;
        for (int i : group[k])
        {
            const auto cell = at.cells[c++].toNearestInt();
            param[i]->rotary = param[i]->knob = true; param[i]->nameBelow = true; param[i]->dialLimit = plan.dial; param[i]->dialPx = plan.dial * T.scale / px;
            if (ps[(size_t) i].toggle) paramToggle[i]->setBounds (cell.withSizeKeepingCentre (std::min (cell.getWidth() - s3 * 2, std::max (T.si (76), wide (*paramToggle[i], 12))), T.si (28)));
            else param[i]->setBounds (cell);
        }
        if (comp && k == 0) grMeterArea = at.cells[c].toNearestInt();
    }
    if (morph && ! two) lfoShape->setBounds ({});
    const auto g0 = fxModules[0].graph;
    instSpectrum.setBounds (g0.isEmpty() ? juce::Rectangle<int>() : g0.reduced (1.0f).toNearestInt());
    if (devMods->isVisible() && fxModsExpanded)
    {
        // (item 1, option B) all of the page for the modulation where its controls don't fit under the dials
        if (devMods->collapsed()) fxModsExpanded = false;
        else if (! devMods->fullyShown())
        {
            for (int i = 0; i < kFxParams; ++i) { param[i]->setBounds ({}); paramToggle[i]->setBounds ({}); }
            lfoShape->setBounds ({}); instSpectrum.setBounds ({}); grMeterArea = {}; fxKnobGrid = {}; fxModules.clear();
            fxBackBtn.setButtonText ("< " + juce::String (fxName (s.type)) + " CONTROLS");
            auto rest = page; auto line = rest.removeFromTop (kh); rest.removeFromTop (gap);
            fxBackBtn.setBounds (line.removeFromLeft (wide (fxBackBtn, 13))); fxBackBtn.setVisible (true); fxBackBtn.toFront (false);
            devMods->setBounds (rest); fxModsExpandedNow = true;
        }
    }
}

void MixerPage::paintEffectPolar (juce::Graphics& g)
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    const auto& s = proc.song.mixer.slot (fxSlot);
    if (browsingPlugins)
    {
        const auto st = proc.pluginHost.scanStatus();
        modern::paint::text (g, proc.pluginHost.isScanning() || st.isNotEmpty() ? st : juce::String ((int) pluginChoices.size()) + (pluginSearch.query.isNotEmpty() || pluginSearch.favouritesOnly ? " FOUND" : " EFFECT PLUG-INS") + " - RIGHT-CLICK ONE TO STAR IT",
                             listStatusArea, T.label (P::css (13)), P::col::soft, juce::Justification::centredLeft);
        return;
    }
    if (s.type == FxType::None)
    {
        P::module (g, fxInfoArea, T);
        modern::paint::text (g, "INSERT " + juce::String (insertOfSlot (fxSlot) + 1) + juce::String::fromUTF8 (" \xc2\xb7 EMPTY"), fxInfoArea.withHeight (T.s (30)).withTrimmedLeft (T.s (9)), T.label (P::css (14)), P::col::of (0x55c5ec), juce::Justification::centredLeft);
        const auto c = fxInfoArea.getCentre(); const bool room = fxInfoArea.getHeight() > T.s (150);
        if (room)
        {
            const auto b = juce::Rectangle<float> (T.s (49), T.s (49)).withCentre ({ c.x, c.y - T.s (38) }); juce::Path o, d; o.addRoundedRectangle (b, T.s (5)); const float dash[] = { T.s (4), T.s (3) };
            juce::PathStrokeType (1.0f).createDashedStroke (d, o, dash, 2); g.setColour (P::col::of (0x537281)); g.fillPath (d);
            g.setColour (P::col::of (0x53c9ef)); g.fillRect (juce::Rectangle<float> (T.s (14), T.s (2.6f)).withCentre (b.getCentre())); g.fillRect (juce::Rectangle<float> (T.s (2.6f), T.s (14)).withCentre (b.getCentre()));
        }
        const float y = room ? c.y - T.s (4) : c.y - T.s (24);
        modern::paint::text (g, "DOUBLE-CLICK AN EMPTY INSERT TO LOAD", { fxInfoArea.getX(), y, fxInfoArea.getWidth(), T.s (26) }, T.label (P::css (18)), P::col::of (0x57c9ed), juce::Justification::centred);
        modern::paint::text (g, juce::String::fromUTF8 ("Built-in effects, VST3 and Audio Units in one loader \xc2\xb7 RETURN loads into the insert picked"), { fxInfoArea.getX(), y + T.s (28), fxInfoArea.getWidth(), T.s (22) }, T.label (P::css (13)), P::col::of (0xa5b4bf), juce::Justification::centred);
        if (! sigPathArea.isEmpty()) paintSignalPath (g);
        return;
    }
    for (const auto& m : fxModules)
    {
        P::module (g, m.box, T); P::moduleHeading (g, m.box.withHeight (T.s (33)).reduced (T.s (9), 0).translated (0, T.s (2)), T, m.name);
        if (! m.graph.isEmpty()) P::graph (g, m.graph, T);
    }
    if (! grMeterArea.isEmpty() && s.type == FxType::Compressor)
    {
        // GAIN REDUCTION, as a dial's cell: the meter from the top down to 24 dB, its value and its name
        auto a = grMeterArea.toFloat(); const float row = T.s (20);
        const float d = param[0]->polarDial().dial.getHeight();
        auto dial = juce::Rectangle<float> (a.getCentreX() - T.s (13), (float) param[0]->getY() + param[0]->polarDial().dial.getY(), T.s (26), d);
        P::graph (g, dial.expanded (T.s (3), 0), T, 1, 4);
        const float f = std::clamp (-grShownDb / 24.0f, 0.0f, 1.0f);
        g.setColour (P::col::hex); g.fillRect (dial.reduced (0, T.s (2)).withHeight ((dial.getHeight() - T.s (4)) * f));
        const float y = dial.getBottom() + T.s (2);
        modern::paint::text (g, grShownDb < -0.05f ? juce::String (grShownDb, 1) + " DB" : juce::String ("0 DB"), a.withY (y).withHeight (row), T.label (P::css (14)), P::col::value, juce::Justification::centred);
        modern::paint::text (g, "GAIN RED", a.withY (y + row).withHeight (row), T.label (P::css (14)), T.text, juce::Justification::centred);
    }
    if (! learnInfoArea.isEmpty())
    {
        const int tr = learnTrackBox.getValue() - 1;
        const auto &a = proc.song.mixer.trackAuto[tr][0], &b = proc.song.mixer.trackAuto[tr][1];
        const auto t = learner.armed ? juce::String ("MOVE A CONTROL, OR CLICK BYPASS") : "A: " + (a.valid() ? juce::String (a.name) : juce::String ("-")) + "   B: " + (b.valid() ? juce::String (b.name) : juce::String ("-"));
        g.setFont (T.label (P::css (12))); g.setColour (learner.armed ? T.accent : P::col::soft); g.drawText (t, learnInfoArea, juce::Justification::centredLeft, true);
    }
    if (! sigPathArea.isEmpty()) paintSignalPath (g);
}

void MixerPage::layoutEffect (juce::Rectangle<int> r)
{
    if (polar()) { layoutEffectPolar (r); return; }
    fxKnobGrid = {};
    grMeterArea = {};
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int bigH = (int) (px * 15);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    const float cw = insetInWindow() ? 0.72f : 1.0f;   // (PG-021: beside the panels, as on the EQ / FX page)
    auto charsW = [px, cw] (int chars) { return (int) (px * 6 * chars * cw + px * 4); };

    if (fxView()) layoutFxChrome (r);
    if (expandedNow())
    {
        // (Checkpoint 13 review) the expanded editor view: the rows under DETACH fold away - the editor has their room
        fxInfoArea = {}; learnInfoArea = {};
        editPluginBtn.setBounds ({});
        const bool note = slotDetached (fxSlot) || editorArea.tooBig() || proc.pluginAt (fxSlot) == nullptr;
        editorArea.setBounds (r);
        pluginInfoArea = note ? r.removeFromTop (rowH * 4).toFloat() : juce::Rectangle<float>();
        return;
    }
    auto types = r.removeFromTop (rowH);
    effectBtn.setBounds (types.removeFromLeft (std::min (charsW (28), types.getWidth() - charsW (22) - gap * 4))); types.removeFromLeft (gap * 2);
    presetBtn.setBounds (types.removeFromLeft (charsW (10))); types.removeFromLeft (gap * 2);
    pluginBtn.setBounds (types.removeFromLeft (charsW (10)));
    // (PW.6) an instrument's FX page with the dock under it (tabs, macros and signal path share the height): BYPASS, DEFAULTS and the effect's words go in the same row: the knobs get the height
    const bool oneRow = dockBelow && fxView() && types.getWidth() > charsW (8) * 2 + gap * 8;
    if (! oneRow) r.removeFromTop (gap * 2);
    if (oneRow) types.removeFromLeft (gap * 2);
    auto row2 = oneRow ? types : r.removeFromTop (rowH);
    bypassBtn.setBounds (row2.removeFromLeft (charsW (8))); row2.removeFromLeft (gap);
    defaultsBtn.setBounds (row2.removeFromLeft (charsW (8))); row2.removeFromLeft (gap * 3);
    fxInfoArea = row2.toFloat();
    r.removeFromTop (gap * 2);
    if (! browsingPlugins && proc.song.mixer.slot (fxSlot).type != FxType::None)
    {
        auto row3 = r.removeFromTop (rowH);
        learnTrackBox.setBounds (row3.removeFromLeft (learnTrackBox.preferredWidth (px))); row3.removeFromLeft (gap * 2);
        learnABtn.setBounds (row3.removeFromLeft (charsW (16))); row3.removeFromLeft (gap);
        learnBBtn.setBounds (row3.removeFromLeft (charsW (16))); row3.removeFromLeft (gap * 2);
        modulateBtn.setBounds (row3.removeFromRight (charsW (8))); row3.removeFromRight (gap * 2);
        learnInfoArea = row3.toFloat();
        r.removeFromTop (gap * 2);
    }
    r.removeFromTop (gap);

    if (browsingPlugins)
    {
        auto bottom = r.removeFromBottom (rowH);
        rescanBtn.setBounds (bottom.removeFromLeft (charsW (6))); bottom.removeFromLeft (gap);
        listCloseBtn.setBounds (bottom.removeFromRight (charsW (18))); bottom.removeFromRight (gap);
        listStatusArea = bottom.toFloat().withTrimmedLeft ((float) gap);
        r.removeFromBottom (gap);
        pluginSearch.setBounds (r.removeFromTop (rowH));
        r.removeFromTop (gap);
        pluginList.setBounds (r);
        return;
    }
    // an instrument's own effect: that instrument's spectrum along the bottom (MOD-V4 B: not while the modulation dock is under the page)
    if (isInstrumentSlot (fxSlot) && ! dockBelow)
    {
        instSpectrum.setBounds (r.removeFromBottom ((int) (px * 22)));
        r.removeFromBottom (gap * 2);
    }
    const auto& s = proc.song.mixer.slot (fxSlot);
    if (s.type == FxType::Plugin && ! fxView() && paramList.isVisible())   // (PW.6: a mixer insert's plug-in - its five dials, as an instrument's)
    {
        editPluginBtn.setBounds (r.removeFromTop ((int) (px * 11)).removeFromLeft ((int) (px * 80)));
        r.removeFromTop (gap);
        paramList.setBounds (r); paramList.setTarget (fxSlot); paramList.toFront (false);
        pluginInfoArea = {};
        return;
    }
    if (s.type == FxType::Plugin && fxView())
    {
        // (Test Build 4, PG-022) the plug-in's own editor here (ATTACH), or a note that it is in its window (DETACH)
        editPluginBtn.setBounds ({});
        editorArea.setBounds (r);
        if (PluginEditorArea::floatingOnly)
        {
            // (MOD-V4 C, M-9) the editor floats: its parameters here - search, LEARN, right-click MAP MODULATION / AUTOMATE
            paramList.setBounds (r);
            paramList.setTarget (fxSlot);
            paramList.toFront (false);
            pluginInfoArea = {};
            return;
        }
        const bool note = slotDetached (fxSlot) || editorArea.tooBig() || proc.pluginAt (fxSlot) == nullptr;
        pluginInfoArea = note ? r.removeFromTop ((int) (px * 11) * 4).toFloat() : juce::Rectangle<float>();
        return;
    }
    if (s.type == FxType::Plugin)
    {
        editPluginBtn.setBounds (r.removeFromTop (bigH).withWidth (charsW (20)));
        r.removeFromTop (gap * 3);
        pluginInfoArea = r.removeFromTop ((int) (px * 11) * 4).toFloat();
        return;
    }
    const auto& ps = fxParams (s.type);
    const int n = std::min ((int) ps.size(), kFxParams);
    if (modern::appliesTo (*this) && modern::live().polar())
    {
        // (Test Build 4, PG-022 / WP5, the approved rotary style) POLAR: each control a knob in a grid, its name over it and its
        // value and unit under it; on / off controls lit keys in the grid. Ranges, defaults and what they do: as before.
        // (Production Workflow D1, owner 20 Dec 2026 - supersedes TB6 D4 option B; PG-028) adaptive sizes: the knobs take the room
        // the page has. The modulation section keeps its body under them; in the height left, the dial is the largest between
        // kFxDialMin and kFxDialMax units for which every control of this effect fits - few controls, big knobs (concept A);
        // a full effect, smaller ones, never under the minimum (then, as before, all cells shrink with the window). The columns
        // spread across the width, each cell at most half again its knob's width, the grid centred. Name / value rows: UI units
        r = r.withTrimmedLeft ((int) (px * 6)).withTrimmedRight ((int) (px * 4)).withTrimmedTop ((int) (px * 4)).withTrimmedBottom ((int) (px * 3));   // (room for the module border)
        auto cellFor = [&] (float unit, float dial, int& w, int& h)
        {
            w = (int) (unit * std::max (dial / 0.9f + 6.0f, 38.0f));
            h = (int) (unit * (dial / 0.9f + 19.5f));
        };
        int areaW = r.getWidth();   // (the knobs' width: the page's, or its left part beside the modulation section)
        auto colsFor = [&] (int w) { return std::max (1, (areaW + gap * 2) / (w + gap * 2)); };
        // in reading order; an on / off key takes two cells when its words need them ("THRU-ZERO: OFF"), a knob one
        // (Mac feedback MF-001) MORPH: the LFO SHAPE selector after LFO DEPTH - three cells, beside the LFO's other controls
        int order[kFxParams], no = 0;
        for (int i = 0; i < n; ++i) if (! (s.type == FxType::Morph && i == kMorphLfoShape)) order[no++] = i;
        if (s.type == FxType::Morph && n > kMorphLfoShape)
        {
            int at = 0;
            while (at < no && order[at] != 6) ++at;   // (LFO DEPTH)
            if (at >= no) order[no++] = kMorphLfoShape;
            else { for (int j = no; j > at + 1; --j) order[j] = order[j - 1]; order[at + 1] = kMorphLfoShape; ++no; }
        }
        // the cells this effect needs, in reading order (an on / off key two when its words need them, MORPH's selector three)
        auto rowsFor = [&] (int w, int cols, int& widest)
        {
            int c = 0, k = 0, cells = 0; widest = 0;
            auto place = [&] (int span) { span = std::min (span, cols); if (c + span > cols) { c = 0; ++k; } c += span; cells += span; widest = std::max (widest, c); };
            for (int oi = 0; oi < no; ++oi)   // (the placement's own order - MORPH's selector after LFO DEPTH)
            {
                const int i = order[oi];
                if (ps[(size_t) i].hidden) continue;
                if (i == kMorphLfoShape && s.type == FxType::Morph && lfoShape->isVisible()) { place (3); continue; }
                place (ps[(size_t) i].toggle && cols >= 2 && charsW (12) > w ? 2 : 1);
            }
            if (s.type == FxType::Compressor) place (1);
            return cells == 0 ? 0 : k + 1;
        };
        // the largest dial (in 0.5-unit steps) for which the controls fit an area
        auto bestDial = [&] (int w, int h, float& out)
        {
            const int keepW = areaW; areaW = w;
            bool ok = false;
            for (float d = kFxDialMax; d >= kFxDialMin - 0.01f && ! ok; d -= 0.5f)
            {
                int cw = 0, ch = 0, wd = 0; cellFor (px, d, cw, ch);
                if (rowsFor (cw, colsFor (cw), wd) * (ch + gap * 2) - gap * 2 <= h) { out = d; ok = true; }
            }
            areaW = keepW;
            return ok;
        };
        const auto page = r;
        const bool mods = devMods->isVisible();
        const int modsPref = mods ? devMods->preferredHeight() : 0, modsGap = gap * 3 + (int) (px * 3);
        // under the knobs (as before), the modulation section taking at most half the page's height ...
        // (item 1: never less than the least that shows its controls - half the page can be less than that)
        const int stackModsH = mods ? std::min (modsPref, std::max ({ page.getHeight() / 2, (int) (px * 15), devMods->minimumHeight() })) + modsGap : 0;
        float dStack = 0.0f, dSide = 0.0f;
        const bool okStack = ! fxDialFixed && bestDial (page.getWidth(), page.getHeight() - stackModsH, dStack);
        // ... or beside them (concept A), the modulation section at the right at its full height, when the page is wide enough
        const int modW = std::max ({ (int) (px * 140), page.getWidth() * 40 / 100, mods ? devMods->preferredWidth() : 0 });
        const int sideW = page.getWidth() - modW - gap * 4;
        // (the knobs within two thirds of the page's height, as the approved item 1 proof; item 1 validation: where they can't, the
        // whole height - beside the section they take nothing from it)
        const bool okSide = ! fxDialFixed && mods && sideW >= (int) (px * 38)
                            && (bestDial (sideW, std::min (page.getHeight(), std::max (modsPref, page.getHeight() * 2 / 3)), dSide)
                                || bestDial (sideW, page.getHeight(), dSide));
        fxModsBeside = okSide && (! okStack || dSide > dStack + 0.01f);
        int cellW = 0, cellH = 0, widest = 1;
        float unit = px, dial = kFxDialMin;
        // ... else under them with the least the section needs to show its controls (two rows of its smallest knobs: item 1) ...
        float dLeast = 0.0f;
        const int leastModsH = mods ? devMods->minimumHeight() + modsGap : 0;
        const bool okLeast = ! fxDialFixed && mods && ! okStack && ! okSide && bestDial (page.getWidth(), page.getHeight() - leastModsH, dLeast);
        // ... else (a crowded page) the knobs first, the modulation section keeping at least its header under them, as before D1
        float dCrowd = 0.0f;
        const int crowdModsH = mods ? (int) (px * 15) + modsGap : 0;
        const bool okCrowd = ! fxDialFixed && ! okStack && ! okSide && ! okLeast && bestDial (page.getWidth(), page.getHeight() - crowdModsH, dCrowd);
        if (fxModsBeside) { dial = dSide; areaW = sideW; cellFor (unit, dial, cellW, cellH); }
        else if (okStack) { dial = dStack; cellFor (unit, dial, cellW, cellH); }
        else if (okLeast) { dial = dLeast; cellFor (unit, dial, cellW, cellH); }
        else if (okCrowd)
        {
            // (item 1) a modulator on the section's tab: the knobs as large as leaves the section one row of its knobs (graph, knobs,
            // MORE...), else at the minimum - the section having all that is left
            float dRow = 0.0f;
            const bool withMod = devMods->modulator() >= 0;
            dial = ! withMod ? dCrowd : bestDial (page.getWidth(), page.getHeight() - devMods->rowHeight() - modsGap, dRow) ? dRow : kFxDialMin;
            cellFor (unit, dial, cellW, cellH);
        }
        else
        {
            // no room even at the minimum: the minimum (D4-B's 12 units for the before / after shots) and, as before, every cell
            // smaller with the window - now by the rows this effect really needs (an on / off key's two cells, MORPH's selector)
            dial = fxDialFixed ? fxDialUnits : kFxDialMin;
            cellFor (unit, dial, cellW, cellH);
            int wd = 0;
            const int rowsNow = fxDialFixed ? (kFxParams + colsFor (cellW) - 1) / colsFor (cellW) : rowsFor (cellW, colsFor (cellW), wd);
            const int need = rowsNow * (cellH + gap * 2) - gap * 2;
            // (the minimum is kept: the knobs shrink below it only when they can't fit the page itself; the modulation section
            // then has what is left under them, as before D1)
            // (M-5: the largest scale whose own rows fit - narrower cells take more columns, so fewer rows than at full size; the single
            //  shrink by the full-size rows left rows of the page empty and the knobs smaller than needed)
            if (need > r.getHeight() && need > 0 && ! fxDialFixed)
            {
                float s = 1.0f;
                for (; s > 0.5f; s -= 0.01f)
                {
                    int w2 = 0, h2 = 0, wd2 = 0; cellFor (px * s, dial, w2, h2);
                    if (rowsFor (w2, colsFor (w2), wd2) * (h2 + gap * 2) - gap * 2 <= r.getHeight()) break;
                }
                // (never smaller than the single shrink, which always fits: its rows are the full-size cells')
                unit = px * std::max ({ 0.5f, s, (float) r.getHeight() / (float) need }); cellFor (unit, dial, cellW, cellH);
            }
            else if (need > r.getHeight() && need > 0) { unit = px * std::max (0.5f, (float) r.getHeight() / (float) need); cellFor (unit, dial, cellW, cellH); }
        }
        fxDialNow = dial * unit / px;
        devMods->setDialCap (std::max (DeviceModPanel::kModDialMin, fxDialNow));   // (D1: the section's knobs never larger than these)
        fxLayoutTier = juce::String (fxModsBeside ? "beside" : okStack ? "stack" : okLeast ? "least" : okCrowd ? "crowd" : "minimum") + " page " + page.toString()
                       + " modsPref " + juce::String (modsPref) + " stackModsH " + juce::String (stackModsH) + " leastModsH " + juce::String (leastModsH)
                       + " dials " + juce::String (dStack, 1) + "/" + juce::String (dSide, 1) + "/" + juce::String (dLeast, 1) + "/" + juce::String (dCrowd, 1);
        r = r.withWidth (areaW);
        const int toggleW = cellW;   // (an on / off key's span is decided on this, here and in rowsFor)
        int cols = colsFor (cellW);
        if (! fxDialFixed)
        {
            // balanced rows: the fewest columns that keep the same number of rows (4 controls on two rows: 2 + 2, not 3 + 1)
            const int rowsN = rowsFor (cellW, cols, widest);
            for (int c = 1; c < cols; ++c) if (rowsFor (cellW, c, widest) == rowsN) { cols = c; break; }
        }
        rowsFor (cellW, cols, widest);
        if (! fxDialFixed)
        {
            // spread: the columns used share the width, a cell at most 1.5 x its knob's; the grid centred in its area
            const int used = std::max (1, std::min (cols, widest));
            const int spread = std::min ((areaW + gap * 2) / used - gap * 2, cellW * 3 / 2);
            if (spread > cellW) cellW = spread;
            const int gridW = used * cellW + (used - 1) * gap * 2;
            if (gridW < areaW) r = r.withTrimmedLeft ((areaW - gridW) / 2).withWidth (gridW);
        }
        int c = 0, k = 0;
        for (int oi = 0; oi < no; ++oi)
        {
            const int i = order[oi];
            if (ps[(size_t) i].hidden) continue;   // (Test Build 6: the GATE's steps have their own editor)
            if (i == kMorphLfoShape && s.type == FxType::Morph && lfoShape->isVisible())
            {
                const int span = std::min (3, cols);
                if (c + span > cols) { c = 0; ++k; }
                const auto cell = juce::Rectangle<int> (r.getX() + c * (cellW + gap * 2), r.getY() + k * (cellH + gap * 2), cellW * span + gap * 2 * (span - 1), cellH);
                lfoShape->setBounds (cell);
                fxKnobGrid = fxKnobGrid.isEmpty() ? cell : fxKnobGrid.getUnion (cell);
                c += span;
                continue;
            }
            const bool tog = ps[(size_t) i].toggle;
            const int span = tog && cols >= 2 && charsW (12) > toggleW ? 2 : 1;   // (as rowsFor counted it: the knob's own width, not the spread one)
            if (c + span > cols) { c = 0; ++k; }
            const auto cell = juce::Rectangle<int> (r.getX() + c * (cellW + gap * 2), r.getY() + k * (cellH + gap * 2),
                                                    cellW * span + gap * 2 * (span - 1), cellH);
            param[i]->rotary = true; param[i]->knob = true;   // (dragged up / down, as a knob)
            param[i]->dialPx = dial * unit / px;              // (PixSlider: the dial at this many units, its labels px * 8)
            if (tog) paramToggle[i]->setBounds (cell.withSizeKeepingCentre (std::min (cell.getWidth(), charsW (12)), rowH + (int) px * 4));
            else param[i]->setBounds (cell);
            fxKnobGrid = fxKnobGrid.isEmpty() ? cell : fxKnobGrid.getUnion (cell);
            c += span;
        }
        if (s.type == FxType::Compressor)
        {
            // (Test Build 6, WP7) the gain reduction meter: one more cell, in the module with the knobs
            if (c + 1 > cols) { c = 0; ++k; }
            grMeterArea = juce::Rectangle<int> (r.getX() + c * (cellW + gap * 2), r.getY() + k * (cellH + gap * 2), cellW, cellH);
            fxKnobGrid = fxKnobGrid.isEmpty() ? grMeterArea : fxKnobGrid.getUnion (grMeterArea);
        }
        // (Test Build 6, WP8) under the knobs, never changing their size: the modulation section (with the GATE's steps as
        // its first tab while a TREMOLO's GATE is on) - its fixed body when there is room, else as much as fits
        if (devMods->isVisible() && fxModsBeside)
        {
            // (PG-028, concept A) beside the knobs: the page's right part, from the knobs' top, at its full body
            const auto side = page.withTrimmedLeft (areaW + gap * 4);
            // (D1, item 1) up to what it uses at this width: its knobs and graph grow with the room (DeviceModPanel::heightFor)
            devMods->setBounds (side.withHeight (std::min (side.getHeight(), std::max (modsPref, devMods->heightFor (side.getWidth())))));
            layoutModsExpanded (page);
            return;
        }
        auto below = page.withTop (fxKnobGrid.isEmpty() ? page.getY() : fxKnobGrid.getBottom() + gap * 3);
        if (devMods->isVisible())
        {
            below.removeFromTop ((int) (px * 3));   // (clear of the module border)
            devMods->setBounds (below.withHeight (std::min (below.getHeight(), devMods->heightFor (below.getWidth()))));   // (D1: with the room it has)
        }
        layoutModsExpanded (page);
        return;
    }
    for (int i = 0; i < n; ++i) { param[i]->rotary = false; param[i]->knob = false; }
    // up to 6 in one column; more in two side by side (Test Build 6: a hidden control takes no row)
    int shown[kFxParams], nv = 0;
    for (int i = 0; i < n; ++i) if (! ps[(size_t) i].hidden) shown[nv++] = i;
    const int cols = nv > 6 ? 2 : 1, perCol = (nv + cols - 1) / std::max (1, cols);
    auto area = r.withWidth (std::min (r.getWidth(), cols == 1 ? charsW (72) : charsW (140)));
    const int colW = (area.getWidth() - (cols - 1) * gap * 4) / cols;
    for (int j = 0; j < nv; ++j)
    {
        const int i = shown[j];
        const int c = j / std::max (1, perCol), k = j % std::max (1, perCol);
        auto row = juce::Rectangle<int> (area.getX() + c * (colW + gap * 4), area.getY() + k * (bigH + gap * 2), colW, bigH);
        if (ps[(size_t) i].toggle) paramToggle[i]->setBounds (row.withWidth (charsW (14)));
        else param[i]->setBounds (row);
    }
}
} // namespace prv::ui
