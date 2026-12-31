// Paula's Revenge - the modern design system: tokens and painters (see ModernTheme.h)
#include "ModernTheme.h"
#include "PolarPaint.h"
#include "PrvFonts.h"
#include "../Widgets.h"
#include <cmath>

namespace prv::ui::modern
{
namespace
{
    juce::Typeface::Ptr typeface (const void* data, size_t size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, size);
    }
    juce::Typeface::Ptr barlow()           { static auto t = typeface (PrvFonts::BarlowCondensedSemiBold_ttf, PrvFonts::BarlowCondensedSemiBold_ttfSize); return t; }
    juce::Typeface::Ptr jetbrains()        { static auto t = typeface (PrvFonts::JetBrainsMonoBold_ttf, PrvFonts::JetBrainsMonoBold_ttfSize); return t; }
    juce::Font fontOf (juce::Typeface::Ptr t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
    constexpr float kArcStart = -2.35619449f, kArcEnd = 2.35619449f;   // 7:30 to 4:30, clockwise from 12
    juce::Colour c (juce::uint32 argb) { return juce::Colour (argb); }
}

juce::Font Tokens::label (float h) const
{
    auto f = fontOf (barlow(), s (h));
    return letterSpacing > 0 ? f.withExtraKerningFactor (letterSpacing) : f;
}
juce::Font Tokens::labelLight (float h) const
{
    auto f = fontOf (barlow(), s (h));
    return letterSpacing > 0 ? f.withExtraKerningFactor (letterSpacing) : f;
}
juce::Font Tokens::mono (float h) const { return fontOf (jetbrains(), s (h)); }

Tokens Tokens::make (float scale)
{
    Tokens t;
    t.scale = scale;
    // (PW.7) the approved reference's own colours (docs/design/approved-polar-v3-2026-12-25)
    t.window = pc (0xff151a22); t.windowLift = pc (0xff151a22);
    t.plate = pc (0xff202630); t.plateTop = pc (0xff252d38); t.plateFoot = pc (0xff1b222b); t.plateRim = pc (0xff394b58); t.edge = pc (0xff394b58);
    t.keyTop = pc (0xff34434e); t.keyMid = pc (0xff27333e); t.keyFoot = pc (0xff202832); t.keyEdge = pc (0xff465866);
    t.text = pc (0xffdce6ee); t.muted = pc (0xffa3b0bc); t.dim = pc (0xff657783); t.disabledText = pc (0xff6d7986); t.fieldLabel = pc (0xffb5c5cf);
    t.screen = pc (0xff121922); t.screenTop = pc (0xff121922); t.well = pc (0xff121922); t.wellEdge = pc (0xff445364);
    t.dropdown = pc (0xff121922); t.grid = pc (0xff263442); t.track = pc (0xff10161f); t.bezel = pc (0xff121820);
    t.accent = pc (0xff39c5f0); t.accentDeep = pc (0xff173b4d); t.second = pc (0xff31d3f7); t.mod = pc (0xffb391fa);
    t.hot = pc (0xffff5971); t.amber = pc (0xfff2c14e); t.rim = pc (0xff32d0f1); t.ice = pc (0xffd3f6ff);
    t.onTop = pc (0xff173b4d); t.onFoot = pc (0xff15313e); t.onRim = pc (0xff32d0f1);
    t.onBTop = pc (0xff173b4d); t.onBFoot = pc (0xff15313e); t.onBRim = pc (0xff32d0f1);
    t.recTop = pc (0xff612b3c); t.recFoot = pc (0xff35222d); t.recRim = pc (0xffff5971);
    t.sliderFrom = pc (0xff27b8ee); t.sliderTo = pc (0xff3dc6f2);
    t.specFrom = pc (0xff27b8ee); t.specTo = pc (0xff5ecded);
    const juce::uint32 tc[8] = { 0xff55c8e8, 0xffa7a5f3, 0xffaf9fed, 0xff7bd6bd, 0xffefa3cc, 0xfff0c375, 0xff72cdd0, 0xffe89bb9 };
    for (int i = 0; i < 16; ++i) t.trackColour[i] = scheme::track (i, tc[i & 7]);
    t.plateRadius = 5; t.keyRadius = 4; t.wellRadius = 3;
    t.letterSpacing = 0.025f; t.uppercaseLabels = true;
    return t;
}

const Tokens& Tokens::get()
{
    static Tokens p = make (1.0f); static scheme::Scheme of = scheme::current();
    if (! (of == scheme::current())) { p = make (1.0f); of = scheme::current(); }   // (PW.9: another colour scheme)
    return p;
}

Tokens& live() { static Tokens t = Tokens::make (1.0f); return t; }
void setLive (float scale) { if (live().scale != scale) live() = Tokens::make (scale); }
void remakeLive() { live() = Tokens::make (live().scale); }
juce::String symbols (const juce::String& s)
{
    juce::String o;
    for (auto ch : s)
    {
        switch ((int) ch)
        {
            case 1: o << juce::String::fromUTF8 ("\xe2\x96\xb8"); break;   // play
            case 2: o << juce::String::fromUTF8 ("\xe2\x96\xaa"); break;   // stop
            case 3: o << juce::String::fromUTF8 ("\xe2\x96\xb2"); break;   // up
            case 4: o << juce::String::fromUTF8 ("\xe2\x96\xbc"); break;   // down
            case 5: o << juce::String::fromUTF8 ("\xe2\x97\x8f"); break;   // record
            default: o += ch;
        }
    }
    return o;
}

namespace paint
{
void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour col, float width, float spread, float strength)
{
    for (int k = 4; k >= 1; --k)
    {
        const float f = (float) k / 4.0f;
        g.setColour (col.withMultipliedAlpha (strength * (1.0f - f) * (1.0f - f) * 0.9f + 0.03f * strength));
        g.strokePath (p, juce::PathStrokeType (width + spread * f * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}
void glowFill (juce::Graphics& g, const juce::Path& p, juce::Colour col, float spread, float strength)
{
    for (int k = 4; k >= 1; --k)
    {
        const float f = (float) k / 4.0f;
        g.setColour (col.withMultipliedAlpha (strength * (1.0f - f) * 0.5f));
        g.strokePath (p, juce::PathStrokeType (spread * f * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void text (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, juce::Font f, juce::Colour col, juce::Justification j, float kerning)
{
    if (kerning != 0) f = f.withExtraKerningFactor (kerning);
    g.setFont (f); g.setColour (col);
    g.drawText (s, r, j, false);
}

void window (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t)
{
    g.fillAll (t.window); juce::ignoreUnused (r); return;
}

void sectionTitle (juce::Graphics& g, juce::Rectangle<float> row, const Tokens& t, const juce::String& title)
{
    polar::moduleHeading (g, row, t, title); return;
}

juce::Rectangle<float> plate (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& title)
{
    polar::module (g, r, t);
    auto inside = r.reduced (t.s (8), t.s (6));
    if (title.isNotEmpty()) { polar::moduleHeading (g, inside.removeFromTop (t.s (22)), t, title); inside.removeFromTop (t.s (4)); }
    return inside;
}

void well (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, bool screen, bool focus)
{
    polar::field (g, r, t, focus); juce::ignoreUnused (screen); return;
}

void key (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& label, bool on, KeyKind kind, State st,
          float textHeight, bool angled)
{
    const float rad = t.s (t.keyRadius);
    polar::key (g, r, t, label, on, kind, st, textHeight); return;
}

void led (juce::Graphics& g, juce::Point<float> c0, float d, const Tokens& t, bool on, juce::Colour colour, float glow)
{
    const auto col = colour.isTransparent() ? t.accent : colour;
    juce::Rectangle<float> r (d, d); r.setCentre (c0);
    if (on)
    {
        for (int k = 3; k >= 1; --k)
        {
            g.setColour (col.withAlpha (0.10f * glow * (float) (4 - k) * 1.2f));
            g.fillEllipse (r.expanded (d * 0.28f * glow * (float) k));
        }
        juce::ColourGradient gr (pc (0xffe6faff), c0.x - d * 0.15f, c0.y - d * 0.2f,
                                 t.accentDeep, c0.x + d * 0.5f, c0.y + d * 0.5f, true);
        gr.addColour (0.45, col);
        g.setGradientFill (gr); g.fillEllipse (r);
    }
    else
    {
        juce::ColourGradient gr (pc (0xff3a4250), c0.x, c0.y - d * 0.3f,
                                 pc (0xff1a1f27), c0.x, c0.y + d * 0.5f, true);
        g.setGradientFill (gr); g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawEllipse (r, t.s (0.8f));
    }
}

void knob (juce::Graphics& g, juce::Rectangle<float> area, const Tokens& t, float value, bool bipolar, float modFrom, float modTo,
           float modLive, int steps, State st)
{
    polar::knob (g, area, t, value, bipolar, steps, st);
    if (modTo >= 0) polar::ring (g, area, t, modFrom, modTo, modLive, t.mod);
    return;
}

void hslider (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float value, State st, float modFrom, float modTo)
{
    // (the reference's range: a thin track, filled to the value, a round thumb)
    const float x01 = juce::jlimit (0.0f, 1.0f, value), h0 = std::max (3.0f, t.s (6)), d0 = std::min (r.getHeight(), t.s (15)), a0 = st.enabled ? 1.0f : 0.4f;
    const auto tr = r.withSizeKeepingCentre (r.getWidth(), h0);
    const float x0 = tr.getX() + d0 * 0.5f + (tr.getWidth() - d0) * x01;
    g.setColour (polar::col::of (0x2a333e).withMultipliedAlpha (a0)); g.fillRoundedRectangle (tr, h0 * 0.5f);
    if (modTo >= 0) { g.setColour (t.mod.withAlpha (0.55f * a0)); g.fillRoundedRectangle (tr.withX (tr.getX() + tr.getWidth() * modFrom).withRight (tr.getX() + tr.getWidth() * modTo).expanded (0, t.s (3)), t.s (2)); }
    g.setColour (t.accent.withMultipliedAlpha (a0)); g.fillRoundedRectangle (tr.withRight (x0), h0 * 0.5f);
    const auto th = juce::Rectangle<float> (d0, d0).withCentre ({ x0, tr.getCentreY() });
    g.setColour (juce::Colours::black.withAlpha (0.4f * a0)); g.fillEllipse (th.translated (0, 1).expanded (0.5f));
    g.setColour (t.accent.interpolatedWith (pc (0xffffffff), st.hover || st.pressed ? 0.35f : 0.12f).withMultipliedAlpha (a0)); g.fillEllipse (th);
    return;
}

void fader (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float value01, float unity01, State st, bool showScale, float fit)
{
    const float v = juce::jlimit (0.0f, 1.0f, value01);
    const float f = juce::jlimit (0.3f, 1.0f, fit);
    auto fs = [&] (float u) { return t.s (u * f); };   // (a size that shrinks with the fit; at 1 exactly t.s)
    auto area = r;
    auto scaleArea = showScale ? area.removeFromLeft (std::max (area.getWidth() * 0.42f, fs (34))) : juce::Rectangle<float> {};
    const float alpha = st.enabled ? 1.0f : 0.35f;
    auto chan = area.withSizeKeepingCentre (std::max (2.0f, fs (6)), area.getHeight() - t.s (26));
    // recessed channel
    const float y = chan.getBottom() - chan.getHeight() * v;
    if (showScale)
    {
        // dB marks: +6, 0 (unity), -6, -12, -24, -48, -inf  (positions from the caller's unity and a log taper)
        const std::pair<const char*, float> marks[] = { { "+6", 1.0f }, { "0", unity01 }, { "-6", unity01 * 0.80f }, { "-12", unity01 * 0.62f },
                                                        { "-24", unity01 * 0.38f }, { "-48", unity01 * 0.14f }, { "-INF", 0.0f } };
        // (MF-002) at a fit below 1 the numbers are set a size smaller (never under 8 units); if they don't all fit the scale,
        // only the unity's 0 is written - every mark is still drawn
        const auto font = t.mono (f < 1.0f ? std::max (8.0f, 9.5f * f) : 9.5f);
        const float room = scaleArea.getWidth() - fs (12);
        bool allFit = true;
        if (f < 1.0f) for (auto& [lbl, p] : marks) allFit = allFit && juce::GlyphArrangement::getStringWidth (font, lbl) <= room;
        for (auto& [lbl, p] : marks)
        {
            const float my = chan.getBottom() - chan.getHeight() * p;
            const bool u = std::abs (p - unity01) < 0.001f;
            g.setColour (u ? t.text : t.dim);
            g.fillRect (juce::Rectangle<float> (scaleArea.getRight() - fs (u ? 10 : 6), my - t.s (0.5f), fs (u ? 10 : 6), t.s (1)));
            if (allFit || u)
                text (g, lbl, juce::Rectangle<float> (scaleArea.getX(), my - t.s (7), room, t.s (14)), font, u ? t.text : t.muted,
                      juce::Justification::centredRight);
        }
    }
    // unity line across the channel
    polar::fader (g, chan, juce::Rectangle<float> (fs (28), fs (36)).withCentre ({ chan.getCentreX(), y }), t, st); return;
}

void meter (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float level, float peak, juce::Colour col, int segments)
{
    polar::meter (g, r, t, level, peak); juce::ignoreUnused (col, segments); return;
}

void tab (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& label, bool on, State st)
{
    polar::key (g, r, t, label, on, KeyKind::Normal, st, 0); return;
}

void numberBox (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& lbl, const juce::String& value, State st, float labelWidth)
{
    auto a = r;
    const float th = polar::keyTextFor (r, t);
    if (lbl.isNotEmpty()) text (g, t.caps (lbl), a.removeFromLeft (labelWidth > 0 ? labelWidth : t.s (34)), t.label (polar::css (11)), t.fieldLabel, juce::Justification::centredLeft);
    const float bw = std::min (a.getHeight() * 0.95f, a.getWidth() * 0.3f);
    State ks = st; ks.focus = false;
    polar::key (g, a.removeFromLeft (bw), t, juce::String::fromUTF8 ("\xe2\x88\x92"), false, KeyKind::Normal, ks, 0);
    polar::key (g, a.removeFromRight (bw), t, "+", false, KeyKind::Normal, ks, 0);
    a = a.reduced (t.s (3), t.s (1));
    polar::field (g, a, t, st.focus);
    text (g, value, a, t.mono (th * 0.98f), st.enabled ? t.text : t.disabledText, juce::Justification::centred);
    return;
}

void dropdown (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& s, State st)
{
    polar::choice (g, r, t, s, st); return;
}

void spectrum (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const float* bars, const float* peaks, int n)
{
    if (n <= 0) return;
    const float gap = t.s (3), w = (r.getWidth() - gap * (float) (n - 1)) / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float x = r.getX() + (w + gap) * (float) i;
        const float h = r.getHeight() * juce::jlimit (0.0f, 1.0f, bars[i]);
        auto b = juce::Rectangle<float> (x, r.getBottom() - h, w, h);
        juce::ColourGradient gr (t.specFrom.darker (0.6f), 0, r.getBottom(), t.specFrom.interpolatedWith (t.specTo, (float) i / (float) n), 0, r.getY() + r.getHeight() * 0.2f, false);
        g.setColour (t.accent.withAlpha (0.12f)); g.fillRect (b.expanded (t.s (1.5f), 0));
        g.setGradientFill (gr); g.fillRect (b);
        if (peaks != nullptr)
        {
            const float py = r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, peaks[i]);
            g.setColour (pc (0xffffffff).withAlpha (0.9f)); g.fillRect (juce::Rectangle<float> (x, py - t.s (2), w, t.s (2)));
        }
    }
}

void waveform (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const float* s, int n, juce::Colour col)
{
    if (n < 2) return;
    juce::Path p;
    for (int i = 0; i < n; ++i)
    {
        const float x = r.getX() + r.getWidth() * (float) i / (float) (n - 1);
        const float y = r.getCentreY() - r.getHeight() * 0.45f * juce::jlimit (-1.0f, 1.0f, s[i]);
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    const auto cc = col.isTransparent() ? t.accent : col;
    glowStroke (g, p, cc, t.s (1.2f), t.s (2), 0.35f);
    g.setColour (cc); g.strokePath (p, juce::PathStrokeType (t.s (1.2f)));
}

void helix (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t)
{
    // a small double helix: two strands crossing, one in each colour
    for (int strand = 0; strand < 2; ++strand)
    {
        juce::Path p;
        for (int i = 0; i <= 40; ++i)
        {
            const float f = (float) i / 40.0f;
            const float x = r.getCentreX() + r.getWidth() * 0.42f * std::sin (f * juce::MathConstants<float>::twoPi * 1.25f + (strand ? juce::MathConstants<float>::pi : 0.0f));
            const float y = r.getY() + r.getHeight() * f;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        const auto col = strand ? t.second.interpolatedWith (t.accent, 0.0f) : t.accent;
        glowStroke (g, p, col, t.s (2.2f), t.s (2), 0.4f);
        g.setColour (strand ? pc (0xff3a7bd5) : col);
        g.strokePath (p, juce::PathStrokeType (t.s (2.2f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void wordmark (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t)
{
    auto a = r;
    helix (g, a.removeFromLeft (r.getHeight() * 0.42f).reduced (0, r.getHeight() * 0.06f), t);
    a.removeFromLeft (t.s (12));
    juce::String name ("TWISTED TRACKER");   // (PF-010; the double helix beside it is unchanged)
    juce::Font f = t.label (37).withExtraKerningFactor (0.09f);   // (MUTATOR a little smaller: item 5)
    auto nameArea = a;
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, name, nameArea.getX(), nameArea.getCentreY() + f.getAscent() * 0.38f);
    juce::Path p; ga.createPath (p);
    glowFill (g, p, t.accent, t.s (5), 0.35f);
    juce::ColourGradient gr = juce::ColourGradient (pc (0xff7fe2ff), 0, p.getBounds().getY(), pc (0xff1d9be0), 0, p.getBounds().getBottom(), false);
    gr.addColour (0.5, t.accent);
    g.setGradientFill (gr); g.fillPath (p);
}

void textFit (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, const Tokens& t, bool mono, juce::Colour col,
              juce::Justification j, float maxHeight)
{
    if (s.isEmpty() || r.isEmpty()) return;
    float h = std::min (maxHeight, r.getHeight() * 0.8f);
    auto font = [&] (float hh) { return mono ? t.mono (hh / t.scale) : t.label (hh / t.scale); };
    const auto shown = mono ? s : t.caps (s);
    while (h > 5.0f && juce::GlyphArrangement::getStringWidth (font (h), shown) > r.getWidth()) h -= 0.5f;
    text (g, shown, r, font (h), col, j, mono ? 0.0f : t.letterSpacing);
}
} // namespace paint
} // namespace prv::ui::modern
