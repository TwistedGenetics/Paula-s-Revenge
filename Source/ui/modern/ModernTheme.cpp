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
    juce::Typeface::Ptr montserratBold()   { static auto t = typeface (PrvFonts::MontserratBold_ttf, PrvFonts::MontserratBold_ttfSize); return t; }
    juce::Typeface::Ptr montserratMedium() { static auto t = typeface (PrvFonts::MontserratMedium_ttf, PrvFonts::MontserratMedium_ttfSize); return t; }
    juce::Typeface::Ptr barlow()           { static auto t = typeface (PrvFonts::BarlowCondensedSemiBold_ttf, PrvFonts::BarlowCondensedSemiBold_ttfSize); return t; }
    juce::Typeface::Ptr jetbrains()        { static auto t = typeface (PrvFonts::JetBrainsMonoBold_ttf, PrvFonts::JetBrainsMonoBold_ttfSize); return t; }
    juce::Font fontOf (juce::Typeface::Ptr t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
    constexpr float kArcStart = -2.35619449f, kArcEnd = 2.35619449f;   // 7:30 to 4:30, clockwise from 12
    juce::Colour c (juce::uint32 argb) { return juce::Colour (argb); }
}

juce::Font Tokens::label (float h) const
{
    auto f = fontOf (polar() ? barlow() : montserratBold(), s (h));
    return letterSpacing > 0 ? f.withExtraKerningFactor (letterSpacing) : f;
}
juce::Font Tokens::labelLight (float h) const
{
    auto f = fontOf (polar() ? barlow() : montserratMedium(), s (h));
    return letterSpacing > 0 ? f.withExtraKerningFactor (letterSpacing) : f;
}
juce::Font Tokens::mono (float h) const { return fontOf (jetbrains(), s (h)); }

Tokens Tokens::make (Look look, float scale)
{
    Tokens t;
    t.look = look; t.scale = scale;
    if (look == Look::Mutator)
    {
        t.window = c (0xff0d0d0d); t.windowLift = c (0xff0d0d0d);
        t.plate = c (0xff151515); t.plateTop = c (0xff1b1b1b); t.plateFoot = c (0xff111111); t.plateRim = c (0xff262626); t.edge = c (0xff3a3a3a);
        t.keyTop = c (0xff2a2a2a); t.keyMid = c (0xff1c1c1c); t.keyFoot = c (0xff161616); t.keyEdge = c (0xff3a3a3a);
        t.text = c (0xfff2f4f3); t.muted = c (0xff9fb0c0); t.dim = c (0xff5d6b7c); t.disabledText = c (0xff5a6470); t.fieldLabel = c (0xff9fb0c0);
        t.screen = c (0xff081120); t.screenTop = c (0xff0e1a2c); t.well = c (0xff081120); t.wellEdge = c (0xff2b2b2b);
        t.dropdown = c (0xff0e1a2c); t.grid = c (0xff16243a); t.track = c (0xff1d2c40); t.bezel = c (0xff0b0b0b);
        t.accent = c (0xff7ee08a); t.accentDeep = c (0xff1f5a2a); t.second = c (0xff3fd0d8); t.mod = c (0xff3fd0d8);
        t.hot = c (0xffff6f61); t.amber = c (0xffffb23f); t.rim = c (0xff7ee08a); t.ice = c (0xffd8ffe0);
        t.onTop = c (0xff24482d); t.onFoot = c (0xff11261a); t.onRim = c (0xff7ee08a);
        t.onBTop = c (0xff17393d); t.onBFoot = c (0xff102a2e); t.onBRim = c (0xff3fd0d8);
        t.recTop = c (0xff4a1d1a); t.recFoot = c (0xff2a1210); t.recRim = c (0xffff6f61);
        t.sliderFrom = c (0xff7ee08a); t.sliderTo = c (0xff3fd0d8);
        t.specFrom = c (0xff7ee08a); t.specTo = c (0xff3fd0d8);
        const juce::uint32 tc[8] = { 0xff7ee08a, 0xff3fd0d8, 0xffff8a3d, 0xffff5faa, 0xffffcd3c, 0xffad7bff, 0xffff4fe0, 0xff5b8cff };
        for (int i = 0; i < 8; ++i) t.trackColour[i] = c (tc[i]);
        t.plateRadius = 7; t.keyRadius = 6; t.wellRadius = 5;
        t.letterSpacing = 0; t.uppercaseLabels = false;
    }
    else
    {
        // (PW.7) the approved reference's own colours (docs/design/approved-polar-v3-2026-12-25)
        t.window = c (0xff151a22); t.windowLift = c (0xff151a22);
        t.plate = c (0xff202630); t.plateTop = c (0xff252d38); t.plateFoot = c (0xff1b222b); t.plateRim = c (0xff394b58); t.edge = c (0xff394b58);
        t.keyTop = c (0xff34434e); t.keyMid = c (0xff27333e); t.keyFoot = c (0xff202832); t.keyEdge = c (0xff465866);
        t.text = c (0xffdce6ee); t.muted = c (0xffa3b0bc); t.dim = c (0xff657783); t.disabledText = c (0xff6d7986); t.fieldLabel = c (0xffb5c5cf);
        t.screen = c (0xff121922); t.screenTop = c (0xff121922); t.well = c (0xff121922); t.wellEdge = c (0xff445364);
        t.dropdown = c (0xff121922); t.grid = c (0xff263442); t.track = c (0xff10161f); t.bezel = c (0xff121820);
        t.accent = c (0xff39c5f0); t.accentDeep = c (0xff173b4d); t.second = c (0xff31d3f7); t.mod = c (0xffb391fa);
        t.hot = c (0xffff5971); t.amber = c (0xfff2c14e); t.rim = c (0xff32d0f1); t.ice = c (0xffd3f6ff);
        t.onTop = c (0xff173b4d); t.onFoot = c (0xff15313e); t.onRim = c (0xff32d0f1);
        t.onBTop = c (0xff173b4d); t.onBFoot = c (0xff15313e); t.onBRim = c (0xff32d0f1);
        t.recTop = c (0xff612b3c); t.recFoot = c (0xff35222d); t.recRim = c (0xffff5971);
        t.sliderFrom = c (0xff27b8ee); t.sliderTo = c (0xff3dc6f2);
        t.specFrom = c (0xff27b8ee); t.specTo = c (0xff5ecded);
        const juce::uint32 tc[8] = { 0xff55c8e8, 0xffa7a5f3, 0xffaf9fed, 0xff7bd6bd, 0xffefa3cc, 0xfff0c375, 0xff72cdd0, 0xffe89bb9 };
        for (int i = 0; i < 8; ++i) t.trackColour[i] = c (tc[i]);
        t.plateRadius = 5; t.keyRadius = 4; t.wellRadius = 3;
        t.letterSpacing = 0.025f; t.uppercaseLabels = true;
    }
    return t;
}

const Tokens& Tokens::get (Look look)
{
    static const Tokens m = make (Look::Mutator, 1.0f), p = make (Look::Polar, 1.0f);
    return look == Look::Polar ? p : m;
}

Tokens& live() { static Tokens t = Tokens::make (Look::Mutator, 1.0f); return t; }
void setLive (Look l, float scale) { if (live().look != l || live().scale != scale) live() = Tokens::make (l, scale); }
bool appliesTo (const juce::Component& c)
{
    if (! Theme::skin.custom()) return false;
    // (NEW-092: asked thousands of times a paint; each name was looked up afresh every time - a fifth of the pattern page's painting)
    static const juce::Identifier host ("prvHost"), instrument ("prvInstrument"), modernId ("prvModern");
    const bool heritage = Theme::skin.heritage();
    for (auto* p = &c; p != nullptr; p = p->getParentComponent())
    {
        // (Beta 2) HERITAGE: a built-in synth's own panel is drawn as its hardware (heritage::), not the modern way - except
        // the page's host keys along the top (marked prvHost), which stay the host's
        if (heritage && p->getProperties().contains (host)) return true;
        if (heritage && p->getProperties().contains (instrument)) return false;
        if (const auto* v = p->getProperties().getVarPointer (modernId)) return (bool) *v;
    }
    return live().polar();   // (PW.7: every page of POLAR is the approved design; MUTATOR keeps its marked ones)
}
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
    if (t.polar()) { g.fillAll (t.window); juce::ignoreUnused (r); return; }
    if (t.polar())
    {
        juce::ColourGradient grad (t.windowLift, r.getCentreX(), r.getY(), t.window, r.getCentreX(), r.getY() + r.getHeight() * 0.6f, true);
        g.setGradientFill (grad);
    }
    else g.setColour (t.window);
    g.fillRect (r);
}

static void shadowUnder (juce::Graphics& g, juce::Rectangle<float> r, float radius, float depth, float alpha)
{
    for (int k = 3; k >= 1; --k)
    {
        g.setColour (juce::Colours::black.withAlpha (alpha / (float) (k + 1)));
        g.fillRoundedRectangle (r.translated (0, depth * 0.5f).expanded (depth * (float) k * 0.5f), radius + depth * (float) k * 0.5f);
    }
}

void sectionTitle (juce::Graphics& g, juce::Rectangle<float> row, const Tokens& t, const juce::String& title)
{
    if (t.polar()) { polar::moduleHeading (g, row, t, title); return; }
    if (! t.polar())
    {
        const float d = t.s (11);
        led (g, { row.getX() + d * 0.5f, row.getCentreY() }, d, t, true, {}, 0.5f);
        text (g, title.toUpperCase(), row.withTrimmedLeft (d + t.s (11)), t.label (17.5f), t.text, juce::Justification::centredLeft);
    }
    else
    {
        const auto f = t.label (24);
        const float w = juce::GlyphArrangement::getStringWidth (f, title.toUpperCase()) + t.s (24);
        const float cy = row.getCentreY();
        auto line = [&] (float x0, float x1, bool leftSide)
        {
            juce::ColourGradient gr (t.muted.withAlpha (leftSide ? 0.0f : 0.45f), x0, cy, t.muted.withAlpha (leftSide ? 0.45f : 0.0f), x1, cy, false);
            g.setGradientFill (gr); g.fillRect (juce::Rectangle<float> (x0, cy - t.s (0.5f), x1 - x0, t.s (1)));
        };
        const float l = row.getCentreX() - w * 0.5f, rr = row.getCentreX() + w * 0.5f;
        line (row.getX() + row.getWidth() * 0.12f, l, true);
        line (rr, row.getRight() - row.getWidth() * 0.12f, false);
        text (g, title.toUpperCase(), row, f, t.text, juce::Justification::centred);
    }
}

juce::Rectangle<float> plate (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& title)
{
    if (t.polar())
    {
        polar::module (g, r, t);
        auto inside = r.reduced (t.s (8), t.s (6));
        if (title.isNotEmpty()) { polar::moduleHeading (g, inside.removeFromTop (t.s (22)), t, title); inside.removeFromTop (t.s (4)); }
        return inside;
    }
    const float rad = t.s (t.plateRadius);
    shadowUnder (g, r, rad, t.s (4), 0.35f);
    {
        juce::ColourGradient gr (t.plateTop, 0, r.getY(), t.plateFoot, 0, r.getBottom(), false);
        g.setGradientFill (gr); g.fillRoundedRectangle (r, rad);
    }
    // inner highlight along the top, a dark line in the foot (POLAR)
    g.saveState();
    g.reduceClipRegion (r.toNearestInt());
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (r.reduced (t.s (1)).withTrimmedBottom (r.getHeight() * 0.5f).translated (0, t.s (0.5f)), rad, t.s (1));
    g.restoreState();
    if (t.polar())
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRect (r.reduced (rad, 0).withY (r.getBottom() - t.s (2)).withHeight (t.s (1)));
    }
    else
    {
        // a lit line along the top edge, colour A fading to colour B, fading at the ends
        auto line = r.reduced (rad, 0).withHeight (t.s (1.2f));
        juce::ColourGradient gr (t.accent.withAlpha (0.0f), line.getX(), 0, t.second.withAlpha (0.0f), line.getRight(), 0, false);
        gr.addColour (0.15, t.accent.withAlpha (0.55f)); gr.addColour (0.85, t.second.withAlpha (0.45f));
        g.setGradientFill (gr); g.fillRect (line);
    }
    g.setColour (t.plateRim);
    g.drawRoundedRectangle (r.reduced (t.s (0.5f)), rad, t.s (1));
    if (t.polar())
    {
        // (Test Build 4, Feature Update 5) a modular section border: a thin, quiet cyan line inside the dark rim with a faint
        // halo - each section reads as its own module without lighting it up as selected
        juce::Path edge; edge.addRoundedRectangle (r.reduced (t.s (1.5f)), std::max (1.0f, rad - t.s (1)));
        glowStroke (g, edge, t.onRim, t.s (1), t.s (4), 0.10f);
        g.setColour (t.onRim.withAlpha (0.32f));
        g.strokePath (edge, juce::PathStrokeType (t.s (1.1f)));
    }
    auto inner = r.reduced (t.s (16), t.s (6));
    if (title.isNotEmpty())
    {
        auto row = inner.removeFromTop (t.s (t.polar() ? 30 : 24));
        sectionTitle (g, row, t, title);
        inner.removeFromTop (t.s (8));
    }
    return inner;
}

void well (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, bool screen, bool focus)
{
    if (t.polar()) { polar::field (g, r, t, focus); juce::ignoreUnused (screen); return; }
    const float rad = t.s (t.wellRadius);
    if (! t.polar())
    {
        juce::ColourGradient gr (t.screenTop, 0, r.getY(), t.screen, 0, r.getBottom(), false);
        g.setGradientFill (gr);
    }
    else g.setColour (screen ? t.screen : t.well);
    g.fillRoundedRectangle (r, rad);
    // inner shadow: darker along the top inside
    g.saveState();
    juce::Path clip; clip.addRoundedRectangle (r, rad); g.reduceClipRegion (clip);
    for (int k = 0; k < 3; ++k)
    {
        g.setColour (juce::Colours::black.withAlpha (0.22f - 0.06f * (float) k));
        g.drawRoundedRectangle (r.translated (0, t.s ((float) k + 1)).expanded (t.s (1)), rad, t.s (1.2f));
    }
    g.restoreState();
    g.setColour (focus ? t.accent : t.wellEdge);
    g.drawRoundedRectangle (r.reduced (t.s (0.5f)), rad, t.s (focus ? 1.5f : 1));
    if (t.polar())
    {   // a faint light line under the well
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRect (r.reduced (rad, 0).withY (r.getBottom() + t.s (0.5f)).withHeight (t.s (1)));
    }
}

static juce::Path keyShape (juce::Rectangle<float> r, float rad, bool angled, float slant)
{
    juce::Path p;
    if (! angled) { p.addRoundedRectangle (r, rad); return p; }
    p.startNewSubPath (r.getX() + slant, r.getY());
    p.lineTo (r.getRight(), r.getY());
    p.lineTo (r.getRight() - slant, r.getBottom());
    p.lineTo (r.getX(), r.getBottom());
    p.closeSubPath();
    return p.createPathWithRoundedCorners (rad);
}

void key (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& label, bool on, KeyKind kind, State st,
          float textHeight, bool angled)
{
    const float rad = t.s (t.keyRadius);
    if (t.polar()) { polar::key (g, r, t, label, on, kind, st, textHeight); return; }
    const auto shape = keyShape (r, rad, angled, t.s (10));
    const bool lit = on && st.enabled;
    juce::Colour top = t.keyTop, mid = t.keyMid, foot = t.keyFoot, rim = t.keyEdge, ink = t.text;
    if (lit)
    {
        if (kind == KeyKind::Record) { top = t.recTop; foot = t.recFoot; rim = t.recRim; }
        else if (kind == KeyKind::Secondary) { top = t.onBTop; foot = t.onBFoot; rim = t.onBRim; }
        else { top = t.onTop; foot = t.onFoot; rim = t.onRim; }
        mid = top.interpolatedWith (foot, 0.5f);
        ink = juce::Colours::white;
    }
    if (! st.enabled) ink = t.disabledText;
    // drop shadow (POLAR's keys sit on the plate)
    if (t.polar())
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillPath (shape, juce::AffineTransform::translation (0, t.s (1.5f)));
    }
    // the glow of a lit key
    if (lit) glowStroke (g, shape, rim, t.s (1), t.s (t.polar() ? 7 : 5), t.polar() ? 0.55f : 0.45f);
    {
        juce::ColourGradient gr (st.pressed ? foot : top, 0, r.getY(), st.pressed ? top : foot, 0, r.getBottom(), false);
        gr.addColour (0.5, st.pressed ? mid.darker (0.1f) : mid);
        g.setGradientFill (gr); g.fillPath (shape);
    }
    // a hover lift
    if (st.hover && st.enabled && ! st.pressed)
    {
        g.setColour (juce::Colours::white.withAlpha (0.09f)); g.fillPath (shape);
    }
    if (st.pressed && st.enabled)
    {
        g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillPath (shape);
    }
    // the top sheen and (POLAR) the dark foot line
    g.saveState(); g.reduceClipRegion (shape);
    g.setColour (juce::Colours::white.withAlpha (t.polar() ? 0.10f : 0.07f));
    g.fillRect (r.withHeight (t.s (1)).translated (0, t.s (1)));
    if (t.polar()) { g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (r.withY (r.getBottom() - t.s (1.5f)).withHeight (t.s (1.5f))); }
    g.restoreState();
    g.setColour (st.hover && st.enabled && ! lit ? rim.brighter (0.8f) : rim);
    g.strokePath (shape, juce::PathStrokeType (t.s (lit && ! t.polar() ? 1.5f : 1.0f)));
    if (st.focus && st.enabled)
    {
        g.setColour (t.accent.withAlpha (0.9f));
        g.strokePath (keyShape (r.expanded (t.s (3)), rad + t.s (2.5f), angled, t.s (10)), juce::PathStrokeType (t.s (1.5f)));
    }
    const float th = textHeight > 0 ? textHeight : (t.polar() ? 22.0f : 17.0f);
    auto f = t.label (th);
    auto lbl = t.caps (label);
    if (t.polar() && lit)   // a faint cyan glow behind the lit text
        text (g, lbl, r.translated (0, t.s (0.5f)), f, t.accent.withAlpha (0.35f), juce::Justification::centred);
    auto tr = st.pressed ? r.translated (0, t.s (1)) : r;
    if (lbl.startsWithChar ((juce::juce_wchar) 0x25cf))
    {
        // the REC dot a size smaller than the label, as the concept draws it (UI1_REPORT item 3)
        const auto rest = lbl.substring (1);
        const auto df = f.withHeight (f.getHeight() * 0.72f);
        const float dw = juce::GlyphArrangement::getStringWidth (df, lbl.substring (0, 1)), rw = juce::GlyphArrangement::getStringWidth (f, rest);
        const float x0 = tr.getCentreX() - (dw + rw) * 0.5f;
        text (g, lbl.substring (0, 1), juce::Rectangle<float> (x0, tr.getY(), dw, tr.getHeight()).translated (0, -t.s (0.5f)), df, ink, juce::Justification::centred);
        text (g, rest, juce::Rectangle<float> (x0 + dw, tr.getY(), rw + t.s (2), tr.getHeight()), f, ink, juce::Justification::centredLeft);
        return;
    }
    text (g, lbl, tr, f, ink, juce::Justification::centred);
}

void led (juce::Graphics& g, juce::Point<float> c0, float d, const Tokens& t, bool on, juce::Colour colour, float glow)
{
    const auto col = colour.isTransparent() ? t.accent : colour;
    juce::Rectangle<float> r (d, d); r.setCentre (c0);
    if (on)
    {
        for (int k = 3; k >= 1; --k)
        {
            g.setColour (col.withAlpha (0.10f * glow * (float) (4 - k) * (t.polar() ? 1.2f : 1.0f)));
            g.fillEllipse (r.expanded (d * 0.28f * glow * (float) k));
        }
        juce::ColourGradient gr (t.polar() ? juce::Colour (0xffe6faff) : juce::Colours::white, c0.x - d * 0.15f, c0.y - d * 0.2f,
                                 t.polar() ? t.accentDeep : col.darker (0.9f), c0.x + d * 0.5f, c0.y + d * 0.5f, true);
        gr.addColour (0.45, col);
        g.setGradientFill (gr); g.fillEllipse (r);
    }
    else
    {
        juce::ColourGradient gr (t.polar() ? juce::Colour (0xff3a4250) : juce::Colour (0xff3a3a3a), c0.x, c0.y - d * 0.3f,
                                 t.polar() ? juce::Colour (0xff1a1f27) : juce::Colour (0xff1a1a1a), c0.x, c0.y + d * 0.5f, true);
        g.setGradientFill (gr); g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawEllipse (r, t.s (0.8f));
    }
}

void knob (juce::Graphics& g, juce::Rectangle<float> area, const Tokens& t, float value, bool bipolar, float modFrom, float modTo,
           float modLive, int steps, State st)
{
    if (t.polar())
    {
        polar::knob (g, area, t, value, bipolar, steps, st);
        if (modTo >= 0) polar::ring (g, area, t, modFrom, modTo, modLive, t.mod);
        return;
    }
    const float d = std::min (area.getWidth(), area.getHeight());
    auto r = juce::Rectangle<float> (d, d).withCentre (area.getCentre());
    const auto ctr = r.getCentre();
    const float alpha = st.enabled ? 1.0f : 0.35f;
    const float v = juce::jlimit (0.0f, 1.0f, value);
    const float aV = kArcStart + (kArcEnd - kArcStart) * v;
    const float aFrom = bipolar ? 0.0f : kArcStart;
    auto arcPath = [&] (float radius, float a0, float a1)
    {
        juce::Path p; p.addCentredArc (ctr.x, ctr.y, radius, radius, 0, std::min (a0, a1), std::max (a0, a1), true); return p;
    };
    if (! t.polar())
    {
        // MUTATOR: the encoder. Track arc, value arc with glow, modulation arc outside, a dark cap with grip ridges
        // and a colour-A glow in the cap that rises with the value
        const float ring = d * 0.44f, arcW = d * 0.065f;
        g.setColour (t.track.withMultipliedAlpha (alpha));
        g.strokePath (arcPath (ring, kArcStart, kArcEnd), juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (std::abs (aV - aFrom) > 0.001f)
        {
            const auto vp = arcPath (ring, aFrom, aV);
            if (st.enabled) glowStroke (g, vp, t.accent, arcW, d * 0.05f, 0.5f);
            g.setColour (t.accent.withMultipliedAlpha (alpha));
            g.strokePath (vp, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colours::white.withAlpha (0.35f * alpha));   // the bright core
            g.strokePath (vp, juce::PathStrokeType (arcW * 0.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        if (modTo >= 0)
        {
            const float mr = ring + d * 0.065f;
            const auto mp = arcPath (mr, kArcStart + (kArcEnd - kArcStart) * modFrom, kArcStart + (kArcEnd - kArcStart) * modTo);
            glowStroke (g, mp, t.mod, d * 0.03f, d * 0.03f, 0.45f * alpha);
            g.setColour (t.mod.withMultipliedAlpha (alpha));
            g.strokePath (mp, juce::PathStrokeType (d * 0.03f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (modLive >= 0)
            {
                const float a = kArcStart + (kArcEnd - kArcStart) * modLive;
                const juce::Point<float> p (ctr.x + mr * std::sin (a), ctr.y - mr * std::cos (a));
                led (g, p, d * 0.07f, t, true, t.mod);
            }
        }
        if (steps > 1)
            for (int i = 0; i < steps; ++i)
            {
                const float a = kArcStart + (kArcEnd - kArcStart) * (float) i / (float) (steps - 1);
                const float r0 = ring + d * 0.05f, r1 = ring + d * 0.085f;
                g.setColour (t.dim.withMultipliedAlpha (alpha));
                g.drawLine (ctr.x + r0 * std::sin (a), ctr.y - r0 * std::cos (a), ctr.x + r1 * std::sin (a), ctr.y - r1 * std::cos (a), t.s (1.2f));
            }
        // the cap
        const float capR = d * 0.33f;
        auto cap = juce::Rectangle<float> (capR * 2, capR * 2).withCentre (ctr);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (cap.translated (0, d * 0.02f).expanded (d * 0.01f));
        {
            juce::ColourGradient gr (juce::Colour (0xff3a3d3b), ctr.x, cap.getY(), juce::Colour (0xff0e0f0e), ctr.x, cap.getBottom(), false);
            g.setGradientFill (gr); g.fillEllipse (cap);
        }
        // 48 grip ridges round the cap's edge
        for (int i = 0; i < 36; ++i)   // (UI-2: coarser, as the concept - UI1_REPORT item 1)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / 36.0f;
            const float r0 = capR * 0.80f, r1 = capR * 0.98f;
            g.setColour ((i % 2 ? juce::Colours::white.withAlpha (0.07f) : juce::Colours::black.withAlpha (0.35f)).withMultipliedAlpha (alpha));
            g.drawLine (ctr.x + r0 * std::sin (a), ctr.y - r0 * std::cos (a), ctr.x + r1 * std::sin (a), ctr.y - r1 * std::cos (a), t.s (1.3f));
        }
        // the clear top with the colour-A glow rising with the value
        auto top = cap.reduced (capR * 0.2f);
        {
            const float lift = 0.25f + 0.75f * v;
            juce::ColourGradient gr (t.accent.withAlpha (0.85f * lift * alpha), ctr.x, ctr.y, juce::Colour (0xff141a15), ctr.x, top.getBottom(), true);
            gr.addColour (0.45, t.accent.withAlpha (0.42f * lift * alpha).interpolatedWith (juce::Colour (0xff1a2a1c), 0.35f));   // (broader, softer: item 1)
            g.setGradientFill (gr); g.fillEllipse (top);
        }
        // the gloss across the top
        {
            juce::ColourGradient gr (juce::Colours::white.withAlpha (0.18f * alpha), ctr.x, top.getY(), juce::Colours::white.withAlpha (0.0f), ctr.x, ctr.y, false);
            g.setGradientFill (gr); g.fillEllipse (top.withHeight (top.getHeight() * 0.55f).reduced (top.getWidth() * 0.12f, 0));
        }
        // the lit shaft at the centre
        led (g, ctr, d * 0.07f, t, st.enabled, t.accent.withMultipliedAlpha (0.4f + 0.6f * v));
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawEllipse (cap, t.s (1));
    }
    else
    {
        // POLAR: a dark dome in a sunken ring; a thin cyan arc in the ring with glow; a glowing dot on the dome's rim;
        // three tick dots (minimum, 12 o'clock, maximum); a thin violet modulation arc outside the ring
        const float ringR = d * 0.40f, ringW = d * 0.07f;
        g.setColour (juce::Colour (0xff0e1117).withMultipliedAlpha (alpha));
        g.strokePath (arcPath (ringR, 0, juce::MathConstants<float>::twoPi * 0.9999f), juce::PathStrokeType (ringW));
        if (std::abs (aV - aFrom) > 0.001f)
        {
            const auto vp = arcPath (ringR, aFrom, aV);
            if (st.enabled) glowStroke (g, vp, t.accent, d * 0.045f, d * 0.045f, 0.6f);   // (thicker to the dome: item 2)
            g.setColour (t.accent.withMultipliedAlpha (alpha));
            g.strokePath (vp, juce::PathStrokeType (d * 0.045f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        for (float a : { kArcStart, 0.0f, kArcEnd })
        {
            const float tr = ringR + d * 0.11f;
            g.setColour (t.dim.withMultipliedAlpha (alpha));
            g.fillEllipse (juce::Rectangle<float> (d * 0.03f, d * 0.03f).withCentre ({ ctr.x + tr * std::sin (a), ctr.y - tr * std::cos (a) }));
        }
        if (steps > 1)
            for (int i = 0; i < steps; ++i)
            {
                const float a = kArcStart + (kArcEnd - kArcStart) * (float) i / (float) (steps - 1);
                const float tr = ringR + d * 0.11f;
                g.setColour (t.dim.withMultipliedAlpha (alpha));
                g.fillEllipse (juce::Rectangle<float> (d * 0.022f, d * 0.022f).withCentre ({ ctr.x + tr * std::sin (a), ctr.y - tr * std::cos (a) }));
            }
        if (modTo >= 0)
        {
            const float mr = ringR + d * 0.075f;
            const auto mp = arcPath (mr, kArcStart + (kArcEnd - kArcStart) * modFrom, kArcStart + (kArcEnd - kArcStart) * modTo);
            glowStroke (g, mp, t.mod, d * 0.018f, d * 0.03f, 0.45f * alpha);
            g.setColour (t.mod.withMultipliedAlpha (alpha));
            g.strokePath (mp, juce::PathStrokeType (d * 0.018f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (modLive >= 0)
            {
                const float a = kArcStart + (kArcEnd - kArcStart) * modLive;
                led (g, { ctr.x + mr * std::sin (a), ctr.y - mr * std::cos (a) }, d * 0.05f, t, true, t.mod);
            }
        }
        const float domeR = ringR - ringW * 0.5f - d * 0.01f;
        auto dome = juce::Rectangle<float> (domeR * 2, domeR * 2).withCentre (ctr);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (dome.translated (0, d * 0.025f));
        {
            juce::ColourGradient gr (juce::Colour (0xff4a5262), dome.getX() + domeR * 0.6f, dome.getY() + domeR * 0.45f,
                                     juce::Colour (0xff15181e), dome.getRight(), dome.getBottom(), true);
            gr.addColour (0.45, juce::Colour (0xff2a3039));
            g.setGradientFill (gr); g.fillEllipse (dome);
        }
        g.setColour (juce::Colour (0xff0b0e13)); g.drawEllipse (dome, t.s (1.5f));
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawEllipse (dome.reduced (t.s (1.5f)), t.s (0.8f));
        // the value dot on the dome's rim
        const float dr = domeR * 0.78f;
        led (g, { ctr.x + dr * std::sin (aV), ctr.y - dr * std::cos (aV) }, d * 0.07f, t, st.enabled, t.ice);
    }
    if (st.focus && st.enabled)
    {
        g.setColour (t.accent.withAlpha (0.6f));
        g.drawEllipse (r.reduced (d * 0.005f), t.s (1));
    }
    if (st.hover && st.enabled && ! st.focus)
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillEllipse (r.reduced (d * 0.16f));
    }
}

void hslider (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float value, State st, float modFrom, float modTo)
{
    if (t.polar())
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
        g.setColour (t.accent.interpolatedWith (juce::Colours::white, st.hover || st.pressed ? 0.35f : 0.12f).withMultipliedAlpha (a0)); g.fillEllipse (th);
        return;
    }
    const float v = juce::jlimit (0.0f, 1.0f, value);
    const float slotH = t.s (t.polar() ? 4 : 8);
    auto slot = r.withSizeKeepingCentre (r.getWidth(), slotH);
    const float alpha = st.enabled ? 1.0f : 0.4f;
    g.setColour ((t.polar() ? juce::Colour (0xff0a0c10) : t.track).withMultipliedAlpha (alpha));
    g.fillRoundedRectangle (slot, slotH * 0.5f);
    if (t.polar()) { g.setColour (juce::Colours::white.withAlpha (0.05f)); g.fillRect (slot.withY (slot.getBottom()).withHeight (t.s (1))); }
    const float x = slot.getX() + slot.getWidth() * v;
    if (modTo >= 0)
    {
        auto m = slot.withX (slot.getX() + slot.getWidth() * modFrom).withRight (slot.getX() + slot.getWidth() * modTo).expanded (0, t.s (3));
        g.setColour (t.mod.withAlpha (0.35f * alpha)); g.fillRoundedRectangle (m, t.s (2));
    }
    auto fill = slot.withRight (x);
    if (fill.getWidth() > 0)
    {
        juce::ColourGradient gr (t.sliderFrom, slot.getX(), 0, t.sliderTo, slot.getRight(), 0, false);
        juce::Path fp; fp.addRoundedRectangle (fill, slotH * 0.5f);
        if (st.enabled) { g.setColour (t.sliderTo); glowStroke (g, fp, t.polar() ? t.accent : t.accent, 0, t.s (5), 0.35f); }
        g.setGradientFill (gr); g.setOpacity (alpha); g.fillPath (fp); g.setOpacity (1.0f);
    }
    if (! t.polar())
    {
        const float d = t.s (16);
        auto th = juce::Rectangle<float> (d, d).withCentre ({ x, slot.getCentreY() });
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (th.translated (0, t.s (1.5f)).expanded (t.s (1)));
        juce::ColourGradient gr (juce::Colours::white, th.getCentreX(), th.getY(), juce::Colour (0xffcfd6dc), th.getCentreX(), th.getBottom(), false);
        g.setGradientFill (gr); g.setOpacity (alpha); g.fillEllipse (th); g.setOpacity (1.0f);
        if (st.focus || st.pressed) { g.setColour (t.accent); g.drawEllipse (th.expanded (t.s (2)), t.s (1.5f)); }
        else if (st.hover) { g.setColour (t.accent.withAlpha (0.4f)); g.drawEllipse (th.expanded (t.s (2)), t.s (1)); }
    }
    else
    {
        auto th = juce::Rectangle<float> (t.s (12), t.s (26)).withCentre ({ x, slot.getCentreY() });
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (th.translated (0, t.s (1.5f)), t.s (2));
        juce::ColourGradient gr (juce::Colour (0xffc9d0da), th.getX(), 0, juce::Colour (0xff7c8592), th.getRight(), 0, false);
        gr.addColour (0.5, juce::Colour (0xffe6ebf1));
        g.setGradientFill (gr); g.setOpacity (alpha); g.fillRoundedRectangle (th, t.s (2)); g.setOpacity (1.0f);
        // brushed lines
        for (int i = 0; i < 6; ++i) { g.setColour (juce::Colours::black.withAlpha (0.06f)); g.fillRect (th.getX(), th.getY() + th.getHeight() * (float) i / 6.0f, th.getWidth(), t.s (0.6f)); }
        auto line = th.withSizeKeepingCentre (t.s (2), th.getHeight() - t.s (8));
        juce::Path lp; lp.addRectangle (line);
        if (st.enabled) glowFill (g, lp, t.accent, t.s (3), 0.6f);
        g.setColour (st.enabled ? t.accent : t.dim); g.fillRect (line);
        g.setColour (juce::Colour (0xff0b0e13)); g.drawRoundedRectangle (th, t.s (2), t.s (1));
        if (st.focus || st.pressed) { g.setColour (t.accent); g.drawRoundedRectangle (th.expanded (t.s (2)), t.s (3), t.s (1.2f)); }
        else if (st.hover) { g.setColour (t.accent.withAlpha (0.4f)); g.drawRoundedRectangle (th.expanded (t.s (2)), t.s (3), t.s (1)); }
    }
}

// (Mac feedback MF-002) where a fader's cap and scale sit at a fit: the same sums as fader() below
void faderGeometry (juce::Rectangle<float> r, const Tokens& t, bool showScale, float f, float& scaleRight, float& capL, float& capR)
{
    const float scaleW = showScale ? std::max (r.getWidth() * 0.42f, t.s (34.0f * f)) : 0.0f;
    scaleRight = r.getX() + scaleW;
    const float cx = (scaleRight + r.getRight()) * 0.5f, half = t.s (15.0f * f);
    capL = cx - half; capR = cx + half;
}

float faderFit (juce::Rectangle<float>& r, const Tokens& t, float plateLeft, bool showScale)
{
    float sr = 0, l = 0, rr = 0;
    faderGeometry (r, t, showScale, 1.0f, sr, l, rr);
    // (cleared the meter as drawn at full size - within the 1.5 units 1-8 and 9-16 have always touched it by - and its marks:
    // nothing changes)
    if (rr <= plateLeft + t.s (1.5f) && (! showScale || l >= sr - t.s (0.5f))) return 1.0f;
    // too narrow (POLAR's ALL 16): the fader's room ends 3 units before the meter's plate, and the cap, channel and scale shrink
    // together until the cap has a gap to the marks and the room's end - the scale's width plus the cap and its two gaps: 68 units
    // at full size
    r = r.withRight (std::min (r.getRight(), plateLeft - t.s (3)));
    return juce::jlimit (0.3f, 1.0f, r.getWidth() / t.s (showScale ? 68.0f : 34.0f));
}

void fader (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float value01, float unity01, State st, bool showScale, float fit)
{
    const float v = juce::jlimit (0.0f, 1.0f, value01);
    const float f = juce::jlimit (0.3f, 1.0f, fit);
    auto fs = [&] (float u) { return t.s (u * f); };   // (a size that shrinks with the fit; at 1 exactly t.s)
    auto area = r;
    auto scaleArea = showScale ? area.removeFromLeft (std::max (area.getWidth() * 0.42f, fs (34))) : juce::Rectangle<float> {};
    const float alpha = st.enabled ? 1.0f : 0.35f;
    auto chan = area.withSizeKeepingCentre (std::max (2.0f, fs (t.polar() ? 6 : 8)), area.getHeight() - t.s (26));
    // recessed channel
    if (! t.polar()) { g.setColour (juce::Colours::black.withAlpha (0.8f)); g.fillRoundedRectangle (chan, chan.getWidth() * 0.5f);
    g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawRoundedRectangle (chan.expanded (t.s (1)), chan.getWidth() * 0.5f, t.s (1)); }
    const float y = chan.getBottom() - chan.getHeight() * v;
    if (! t.polar())
    {
        auto lit = chan.withTop (y);
        juce::ColourGradient gr (t.sliderFrom, 0, chan.getBottom(), t.sliderTo, 0, chan.getY(), false);
        juce::Path lp; lp.addRoundedRectangle (lit.reduced (std::min (fs (1.5f), lit.getWidth() * 0.25f), 0), fs (2));
        if (st.enabled) glowStroke (g, lp, t.accent, 0, fs (3), 0.3f);
        g.setGradientFill (gr); g.setOpacity (alpha); g.fillPath (lp); g.setOpacity (1.0f);
    }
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
    if (! t.polar())
    {
        const float uy = chan.getBottom() - chan.getHeight() * unity01;
        g.setColour (t.text.withAlpha (0.35f)); g.fillRect (juce::Rectangle<float> (chan.getX() - fs (4), uy - t.s (0.5f), chan.getWidth() + fs (8), t.s (1)));
    }
    if (t.polar()) { polar::fader (g, chan, juce::Rectangle<float> (fs (28), fs (36)).withCentre ({ chan.getCentreX(), y }), t, st); return; }
    // the cap
    auto cap = juce::Rectangle<float> (fs (t.polar() ? 30 : 30), fs (t.polar() ? 44 : 40)).withCentre ({ chan.getCentreX(), y });   // (MF-002: its proportions at any fit)
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (cap.translated (0, fs (2)).expanded (fs (1)), fs (4));
    if (! t.polar())
    {
        juce::ColourGradient gr (juce::Colour (0xff3a3a3a), 0, cap.getY(), juce::Colour (0xff141414), 0, cap.getBottom(), false);
        gr.addColour (0.48, juce::Colour (0xff242424)); gr.addColour (0.52, juce::Colour (0xff1a1a1a));
        g.setGradientFill (gr); g.fillRoundedRectangle (cap, fs (5));
        g.setColour (t.edge); g.drawRoundedRectangle (cap, fs (5), t.s (1));
        auto line = cap.withSizeKeepingCentre (cap.getWidth() - fs (8), std::max (1.5f, fs (2)));
        juce::Path lp; lp.addRectangle (line);
        if (st.enabled) glowFill (g, lp, t.accent, fs (3), 0.6f);
        g.setColour (st.enabled ? t.accent : t.dim); g.fillRect (line);
    }
    else
    {
        juce::ColourGradient gr (juce::Colour (0xffd5dbe3), 0, cap.getY(), juce::Colour (0xff6d7683), 0, cap.getBottom(), false);
        gr.addColour (0.45, juce::Colour (0xffaab3bf)); gr.addColour (0.5, juce::Colour (0xff59616d)); gr.addColour (0.55, juce::Colour (0xff9aa3af));
        g.setGradientFill (gr); g.fillRoundedRectangle (cap, fs (3));
        g.setColour (juce::Colour (0xff0b0e13)); g.drawRoundedRectangle (cap, fs (3), t.s (1));
        auto line = cap.withSizeKeepingCentre (cap.getWidth() - fs (6), std::max (1.5f, fs (2)));
        juce::Path lp; lp.addRectangle (line);
        if (st.enabled) glowFill (g, lp, t.accent, fs (3), 0.7f);
        g.setColour (st.enabled ? t.accent : t.dim); g.fillRect (line);
    }
    if (st.focus || st.pressed) { g.setColour (t.accent); g.drawRoundedRectangle (cap.expanded (fs (2.5f)), fs (6), t.s (1.2f)); }
    else if (st.hover) { g.setColour (t.accent.withAlpha (0.4f)); g.drawRoundedRectangle (cap.expanded (fs (2.5f)), fs (6), t.s (1)); }
}

void meter (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float level, float peak, juce::Colour col, int segments)
{
    if (t.polar()) { polar::meter (g, r, t, level, peak); juce::ignoreUnused (col, segments); return; }
    const bool vertical = r.getHeight() > r.getWidth();
    const float len = vertical ? r.getHeight() : r.getWidth();
    const float seg = t.s (vertical ? 5 : 6), gap = t.s (2);
    const int n = segments > 0 ? segments : std::max (4, (int) ((len + gap) / (seg + gap)));
    const float step = (len + gap) / (float) n;
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (r.expanded (t.s (1.5f)), t.s (2));
    const int lit = (int) std::round (juce::jlimit (0.0f, 1.0f, level) * (float) n);
    const int pk = (int) std::round (juce::jlimit (0.0f, 1.0f, peak) * (float) n) - 1;
    for (int i = 0; i < n; ++i)
    {
        juce::Rectangle<float> s = vertical ? juce::Rectangle<float> (r.getX(), r.getBottom() - step * (float) (i + 1) + gap, r.getWidth(), step - gap)
                                            : juce::Rectangle<float> (r.getX() + step * (float) i, r.getY(), step - gap, r.getHeight());
        juce::Colour cc = col;
        const float pos = (float) i / (float) n;
        if (pos > 0.92f) cc = t.hot; else if (pos > 0.80f) cc = t.amber;
        if (i < lit)
        {
            g.setColour (cc.withAlpha (0.25f)); g.fillRect (s.expanded (t.s (1)));
            g.setColour (cc); g.fillRect (s);
        }
        else if (i == pk && pk >= 0) { g.setColour (juce::Colours::white); g.fillRect (s); }
        else { g.setColour (cc.withAlpha (0.10f)); g.fillRect (s); }
    }
}

void tab (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& label, bool on, State st)
{
    if (t.polar()) { polar::key (g, r, t, label, on, KeyKind::Normal, st, 0); return; }
    key (g, r, t, label, on, KeyKind::Normal, st, 0, t.polar());
    if (t.polar() && on)
    {   // a short glowing ice line along the foot of a tab that's on
        auto line = r.withSizeKeepingCentre (r.getWidth() * 0.45f, t.s (2)).withY (r.getBottom() - t.s (4));
        juce::Path lp; lp.addRectangle (line);
        glowFill (g, lp, t.ice, t.s (3), 0.8f);
        g.setColour (t.ice); g.fillRect (line);
    }
}

void numberBox (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& lbl, const juce::String& value, State st, float labelWidth)
{
    if (t.polar())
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
    auto a = r;
    if (lbl.isNotEmpty())
    {
        auto la = a.removeFromLeft (labelWidth > 0 ? labelWidth : t.s (52));
        text (g, t.caps (lbl), la, t.label (t.polar() ? 23 : 16.5f), t.fieldLabel, juce::Justification::centredLeft);
    }
    const float bw = a.getHeight() * 0.86f;
    State ks = st; ks.focus = false;
    key (g, a.removeFromLeft (bw), t, juce::String::fromUTF8 ("\xe2\x88\x92"), false, KeyKind::Normal, ks);
    key (g, a.removeFromRight (bw), t, "+", false, KeyKind::Normal, ks);
    a = a.reduced (t.s (5), 0);
    well (g, a, t, false, st.focus);
    if (t.polar()) text (g, value, a.translated (0, t.s (0.5f)), t.mono (26), t.accent.withAlpha (0.3f), juce::Justification::centred);
    text (g, value, a, t.mono (26), st.enabled ? t.text : t.disabledText, juce::Justification::centred);
}

void dropdown (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& s, State st)
{
    if (t.polar()) { polar::choice (g, r, t, s, st); return; }
    if (t.polar()) { g.setColour (t.dropdown); g.fillRoundedRectangle (r, t.s (3)); g.setColour (st.focus ? t.accent : t.wellEdge); g.drawRoundedRectangle (r, t.s (3), t.s (1)); }
    else
    {
        juce::ColourGradient gr (t.screenTop, 0, r.getY(), t.screen, 0, r.getBottom(), false);
        g.setGradientFill (gr); g.fillRoundedRectangle (r, t.s (t.wellRadius));
        g.setColour (st.focus ? t.accent : t.wellEdge.brighter (0.3f)); g.drawRoundedRectangle (r, t.s (t.wellRadius), t.s (st.focus ? 1.5f : 1));
    }
    if (st.hover) { g.setColour (juce::Colours::white.withAlpha (0.04f)); g.fillRoundedRectangle (r, t.s (3)); }
    auto a = r.reduced (t.s (14), 0);
    auto arrow = a.removeFromRight (t.s (14));
    text (g, t.caps (s), a, t.polar() ? t.label (24) : t.labelLight (19), st.enabled ? t.text : t.disabledText, juce::Justification::centredLeft);
    juce::Path tri; const auto c0 = arrow.getCentre();
    tri.addTriangle (c0.x - t.s (4), c0.y - t.s (2), c0.x + t.s (4), c0.y - t.s (2), c0.x, c0.y + t.s (3));
    g.setColour (t.muted); g.fillPath (tri);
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
        if (t.polar()) { g.setColour (t.accent.withAlpha (0.12f)); g.fillRect (b.expanded (t.s (1.5f), 0)); }
        g.setGradientFill (gr); g.fillRect (b);
        if (peaks != nullptr)
        {
            const float py = r.getBottom() - r.getHeight() * juce::jlimit (0.0f, 1.0f, peaks[i]);
            g.setColour (juce::Colours::white.withAlpha (0.9f)); g.fillRect (juce::Rectangle<float> (x, py - t.s (2), w, t.s (2)));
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
        const auto col = strand ? t.second.interpolatedWith (t.accent, t.polar() ? 0.0f : 0.0f) : t.accent;
        glowStroke (g, p, col, t.s (2.2f), t.s (2), 0.4f);
        g.setColour (strand && t.polar() ? juce::Colour (0xff3a7bd5) : col);
        g.strokePath (p, juce::PathStrokeType (t.s (2.2f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void wordmark (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t)
{
    auto a = r;
    helix (g, a.removeFromLeft (r.getHeight() * 0.42f).reduced (0, r.getHeight() * 0.06f), t);
    a.removeFromLeft (t.s (12));
    juce::String name ("TWISTED TRACKER");   // (PF-010; the double helix beside it is unchanged)
    juce::Font f = t.polar() ? t.label (37).withExtraKerningFactor (0.09f) : t.label (31);   // (MUTATOR a little smaller: item 5)
    auto nameArea = a;
    if (! t.polar())
    {
        auto top = nameArea.removeFromTop (r.getHeight() * 0.36f);
        text (g, "TWISTED GENETICS", top, t.label (13), t.text, juce::Justification::bottomLeft);
    }
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, name, nameArea.getX(), nameArea.getCentreY() + f.getAscent() * 0.38f);
    juce::Path p; ga.createPath (p);
    glowFill (g, p, t.polar() ? t.accent : t.accent, t.s (5), 0.35f);
    juce::ColourGradient gr = t.polar()
        ? juce::ColourGradient (juce::Colour (0xff7fe2ff), 0, p.getBounds().getY(), juce::Colour (0xff1d9be0), 0, p.getBounds().getBottom(), false)
        : juce::ColourGradient (t.accent, p.getBounds().getX(), 0, t.second, p.getBounds().getRight(), 0, false);
    if (t.polar()) gr.addColour (0.5, t.accent);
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
