// Paula's Revenge - (PW.7) see PolarPaint.h
#include "PolarPaint.h"

namespace prv::ui::modern::polar
{
namespace
{
    constexpr float kFrom = -2.35619449f, kTo = 2.35619449f;   // 7:30 to 4:30, clockwise from 12 (the reference's 270 degrees from 225)
    void gradient (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour a, juce::Colour b, juce::Colour c, float mid)
    {
        juce::ColourGradient gr (a, 0, r.getY(), c, 0, r.getBottom(), false);
        gr.addColour (mid, b);
        g.setGradientFill (gr); g.fillRoundedRectangle (r, radius);
    }
    // its border is inside the box, as the browser draws it
    void border (juce::Graphics& g, juce::Rectangle<float> r, float radius, float w, juce::Colour c) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * 0.5f), std::max (0.0f, radius - w * 0.5f), w); }
    float hair (const Tokens& t) { return std::max (1.0f, t.s (1)); }
    void innerGlow (juce::Graphics& g, juce::Rectangle<float> r, float radius, float reach, juce::Colour c)
    {
        juce::Graphics::ScopedSaveState s (g);
        juce::Path clip; clip.addRoundedRectangle (r, radius); g.reduceClipRegion (clip);
        for (int k = 0; k < 4; ++k) { const float w = reach * (float) (4 - k) / 4.0f; g.setColour (c.withMultipliedAlpha (0.34f)); g.drawRoundedRectangle (r, radius, w * 2.0f); }
    }
    juce::Path arc (juce::Point<float> c, float radius, float a, float b) { juce::Path p; p.addCentredArc (c.x, c.y, radius, radius, 0, std::min (a, b), std::max (a, b), true); return p; }
}

float keyTextFor (juce::Rectangle<float> r, const Tokens& t)
{
    const float h = r.getHeight() / t.scale;
    return css (h >= 28.5f ? 13.0f : h >= 26.5f ? 12.5f : h >= 24.5f ? 12.0f : h >= 21.0f ? 11.0f : h >= 17.0f ? 10.0f : std::max (7.5f, h * 0.55f));
}

static void words (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, const Tokens& t, float h, juce::Colour c)
{
    // (never cut: narrower first, then smaller)
    auto f = t.label (h);
    const float room = r.getWidth() - t.s (4);
    float w = juce::GlyphArrangement::getStringWidth (f, s);
    if (w > room) { f = f.withHorizontalScale (std::max (0.86f, room / w)); w = juce::GlyphArrangement::getStringWidth (f, s); }
    if (w > room) f = f.withHeight (std::max (t.s (8), f.getHeight() * room / w));
    g.setFont (f); g.setColour (c);
    g.drawText (s, r, juce::Justification::centred, false);
}

void key (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& label, bool on, KeyKind kind, State st, float textHeight)
{
    const float rad = std::min (t.s (4), r.getHeight() * 0.3f), w = hair (t);
    const bool rec = kind == KeyKind::Record && on, lit = on && kind != KeyKind::Outline;
    if (! st.enabled) g.beginTransparencyLayer (0.42f);
    if (rec) gradient (g, r, rad, col::of (0x612b3c), col::of (0x4b2735), col::of (0x35222d), 0.5f);
    else if (lit) gradient (g, r, rad, col::of (0x173b4d), col::of (0x163646), col::of (0x15313e), 0.5f);
    else gradient (g, r, rad, col::of (0x34434e), col::of (0x27333e), col::of (0x202832), 0.55f);
    if (st.pressed && st.enabled) { g.setColour (juce::Colours::black.withAlpha (0.22f)); g.fillRoundedRectangle (r, rad); }
    if (lit) innerGlow (g, r, rad, t.s (6), rec ? col::record.withAlpha (0.22f) : col::of (0x2dcdf3).withAlpha (0.16f));
    border (g, r, rad, w, rec ? col::record : lit ? col::of (0x32d0f1) : st.hover && st.enabled ? col::of (0x77b8cf) : kind == KeyKind::Outline ? col::of (0x32d0f1).withAlpha (0.7f) : col::of (0x465866));
    if (st.focus && st.enabled) border (g, r.expanded (std::round (t.s (2)) + w), rad + t.s (2), w, col::of (0xe6f4ff).withAlpha (0.85f));
    const auto lbl = t.caps (label);
    if (lbl.isNotEmpty())
    {
        const float step = keyTextFor (r, t);
        const float h = textHeight > 0 ? std::min (textHeight, std::max (step, r.getHeight() / t.scale * 0.5f)) : step;
        words (g, lbl, st.pressed ? r.translated (0, w) : r, t, h, rec ? col::of (0xffdce0) : lit ? col::of (0xbaf3ff) : t.text);
    }
    if (! st.enabled) g.endTransparencyLayer();
}

void panel (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t)
{
    const float rad = t.s (5);
    g.setGradientFill (juce::ColourGradient (col::of (0x252d38), r.getX() + r.getWidth() * 0.3f, r.getY(), col::of (0x1b222b), r.getX() + r.getWidth() * 0.6f, r.getY() + r.getHeight() * 0.8f, false));
    g.fillRoundedRectangle (r, rad);
    border (g, r, rad, hair (t), col::panelEdge);
}

void module (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t)
{
    const float rad = t.s (5);
    // (the reference: 155 degrees, #252d38 to #1b222b at 75 %)
    const auto c = r.getCentre(); const float a = juce::degreesToRadians (155.0f), dx = std::sin (a), dy = -std::cos (a), len = std::abs (r.getWidth() * dx) + std::abs (r.getHeight() * dy);
    juce::ColourGradient gr (col::of (0x252d38), c.x - dx * len * 0.5f, c.y - dy * len * 0.5f, col::of (0x1b222b), c.x + dx * len * 0.25f, c.y + dy * len * 0.25f, false);
    g.setGradientFill (gr); g.fillRoundedRectangle (r, rad);
    border (g, r, rad, hair (t), col::moduleEdge);
}

void moduleHeading (juce::Graphics& g, juce::Rectangle<float> row, const Tokens& t, const juce::String& title)
{
    const auto f = t.label (css (14)).withExtraKerningFactor (0.055f);
    const auto s = title.toUpperCase();
    const float w = std::min (row.getWidth(), juce::GlyphArrangement::getStringWidth (f, s) + t.s (16)), cy = std::floor (row.getCentreY()) + 0.5f, h = hair (t);
    const float l = row.getCentreX() - w * 0.5f, r = row.getCentreX() + w * 0.5f;
    const auto rule = col::of (0x657783).withAlpha (0.38f);
    if (l > row.getX() + 2)  { g.setGradientFill (juce::ColourGradient (rule.withAlpha (0.0f), row.getX(), cy, rule, l, cy, false)); g.fillRect (row.getX(), cy - h * 0.5f, l - row.getX(), h); }
    if (r < row.getRight() - 2) { g.setGradientFill (juce::ColourGradient (rule, r, cy, rule.withAlpha (0.0f), row.getRight(), cy, false)); g.fillRect (r, cy - h * 0.5f, row.getRight() - r, h); }
    g.setFont (f); g.setColour (col::of (0xcfdae3)); g.drawText (s, row, juce::Justification::centred, false);
}

void field (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, bool focus)
{
    const float rad = t.s (3);
    g.setColour (col::input); g.fillRoundedRectangle (r, rad);
    border (g, r, rad, hair (t), focus ? col::focus : col::inputEdge);
}

void choice (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& s, State st)
{
    const float rad = t.s (4);
    g.setColour (col::input); g.fillRoundedRectangle (r, rad);
    border (g, r, rad, hair (t), st.focus ? col::focus : st.hover && st.enabled ? col::of (0x77b8cf) : col::of (0x465866));
    auto a = r.reduced (std::min (t.s (10), r.getWidth() * 0.08f), 0);
    const auto arrow = a.removeFromRight (t.s (12));
    const auto c = (st.enabled ? t.text : t.disabledText);
    auto f = t.label (keyTextFor (r, t)); const auto lbl = t.caps (s);
    if (const float w = juce::GlyphArrangement::getStringWidth (f, lbl), room = a.getWidth() - t.s (3); w > room && room > 4) f = f.withHorizontalScale (std::max (0.8f, room / w));
    g.setFont (f); g.setColour (c); g.drawText (lbl, a, juce::Justification::centredLeft, true);
    juce::Path v; const auto m = arrow.getCentre(); const float q = t.s (3.4f);
    v.startNewSubPath (m.x - q, m.y - q * 0.5f); v.lineTo (m.x, m.y + q * 0.55f); v.lineTo (m.x + q, m.y - q * 0.5f);
    g.strokePath (v, juce::PathStrokeType (std::max (1.2f, t.s (1.7f))));
}

// (the reference's dial: its box is the base arc's outer edge; the face sits 9 px inside at 84 px; the modulation band lies 4 px outside it.
// A knob here is given the whole of its room, band included)
static float band (float d) { return juce::jlimit (1.6f, 6.0f, d * 0.058f); }
static float dialRadius (float d, const Tokens&) { return d * 0.5f - band (d) * 0.72f - 0.5f; }
float dialArea (float dial) { return dial * 1.09f + 1.0f; }
float ringRadius (float d, const Tokens& t) { return dialRadius (d, t) + band (d) * 0.22f; }

void knob (juce::Graphics& g, juce::Rectangle<float> area, const Tokens& t, float value, bool bipolar, int steps, State st)
{
    const float d = std::min (area.getWidth(), area.getHeight());
    const auto c = area.getCentre();
    const float R = dialRadius (d, t), wide = R * 0.214f, mid = R - wide * 0.5f;   // (9 of 42)
    const float v = juce::jlimit (0.0f, 1.0f, value), at = kFrom + (kTo - kFrom) * v, from = bipolar ? 0.0f : kFrom;
    if (! st.enabled) g.beginTransparencyLayer (0.38f);
    const juce::PathStrokeType stroke (wide, juce::PathStrokeType::mitered, juce::PathStrokeType::butt);
    g.setColour (col::of (0x10161f)); g.strokePath (arc (c, mid, kFrom, kTo), stroke);
    if (std::abs (at - from) > 0.004f) { g.setColour (st.colour.isTransparent() ? juce::Colour (col::of (0x3dc6f2)) : st.colour); g.strokePath (arc (c, mid, from, at), stroke); }
    if (steps > 1 && steps <= 24)
        for (int i = 0; i < steps; ++i)
        {
            const float a = kFrom + (kTo - kFrom) * (float) i / (float) (steps - 1), sn = std::sin (a), cs = std::cos (a);
            g.setColour (col::of (0x0b1017)); g.drawLine (c.x + (R - wide) * sn, c.y - (R - wide) * cs, c.x + R * sn, c.y - R * cs, std::max (1.0f, R * 0.035f));
        }
    const float face = R - wide;
    const auto f = juce::Rectangle<float> (face * 2, face * 2).withCentre (c);
    for (int k = 3; k >= 1; --k) { g.setColour (juce::Colours::black.withAlpha (0.16f)); g.fillEllipse (f.translated (0, R * 0.05f).expanded ((float) k * R * 0.018f)); }
    {
        juce::ColourGradient gr (col::of (0x536273), f.getX() + f.getWidth() * 0.35f, f.getY() + f.getHeight() * 0.28f, col::of (0x11171c), f.getRight(), f.getBottom(), true);
        gr.addColour (0.55, col::of (0x252c36));
        g.setGradientFill (gr); g.fillEllipse (f);
    }
    g.setColour (col::of (0x0c1116)); g.drawEllipse (f, std::max (1.0f, R * 0.024f));
    {   // the pointer: from near the rim towards the middle
        const float sn = std::sin (at), cs = std::cos (at), r0 = face * 0.50f, r1 = face * 0.88f;
        g.setColour (col::of (0xd3f6ff)); g.drawLine (c.x + r0 * sn, c.y - r0 * cs, c.x + r1 * sn, c.y - r1 * cs, std::max (1.6f, R * 0.066f));
    }
    if ((st.hover || st.pressed) && st.enabled) { g.setColour (pc (0xffffffff).withAlpha (st.pressed ? 0.08f : 0.05f)); g.fillEllipse (f); }
    if (st.focus && st.enabled) { g.setColour (col::focus.withAlpha (0.8f)); g.drawEllipse (juce::Rectangle<float> (d, d).withCentre (c).reduced (0.5f), 1.0f); }
    if (! st.enabled) g.endTransparencyLayer();
}

void ring (juce::Graphics& g, juce::Rectangle<float> area, const Tokens& t, float a01, float b01, float live, juce::Colour c)
{
    const float d = std::min (area.getWidth(), area.getHeight()), r = ringRadius (d, t), w = band (d);
    auto angle = [] (float v) { return kFrom + (kTo - kFrom) * juce::jlimit (0.0f, 1.0f, v); };
    const auto m = area.getCentre();
    if (std::abs (b01 - a01) > 0.002f) { g.setColour (c); g.strokePath (arc (m, r, angle (a01), angle (b01)), juce::PathStrokeType (w, juce::PathStrokeType::mitered, juce::PathStrokeType::butt)); }
    if (live >= 0)
    {
        const float a = angle (live), dot = std::max (4.0f, w * 1.15f);
        const auto q = juce::Rectangle<float> (dot, dot).withCentre ({ m.x + r * std::sin (a), m.y - r * std::cos (a) });
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillEllipse (q.expanded (1.0f));
        g.setColour (c.interpolatedWith (pc (0xffffffff), 0.55f)); g.fillEllipse (q);
    }
}

void fader (juce::Graphics& g, juce::Rectangle<float> chan, juce::Rectangle<float> cap, const Tokens& t, State st)
{
    if (! st.enabled) g.beginTransparencyLayer (0.4f);
    g.setColour (col::of (0x080d12)); g.fillRoundedRectangle (chan, chan.getWidth() * 0.5f);
    const float rad = std::min (t.s (3), cap.getWidth() * 0.12f);
    for (int k = 3; k >= 1; --k) { g.setColour (col::of (0x0a1018).withAlpha (0.28f)); g.fillRoundedRectangle (cap.translated (0, cap.getHeight() * 0.07f).expanded ((float) k * cap.getHeight() * 0.025f), rad); }
    juce::ColourGradient gr (col::of (0xdce3e9), 0, cap.getY(), col::of (0x758799), 0, cap.getBottom(), false);
    gr.addColour (0.45, col::of (0x9aaab9)); gr.addColour (0.55, col::of (0x9baab7));
    g.setGradientFill (gr); g.fillRoundedRectangle (cap, rad);
    g.setColour (col::of (0x6ed5ee)); g.fillRect (cap.withSizeKeepingCentre (cap.getWidth(), std::max (1.5f, cap.getHeight() * 0.08f)));
    border (g, cap, rad, hair (t), st.focus || st.pressed ? col::focus : col::of (0x7991a6));
    if (st.hover && ! st.pressed) { g.setColour (pc (0xffffffff).withAlpha (0.10f)); g.fillRoundedRectangle (cap, rad); }
    if (! st.enabled) g.endTransparencyLayer();
}

// (the owner's test A9) the colours say where the level is: blue, amber from -6 dB, red from 0 dB - on every strip, and on both displays of the master
void meter (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float level, float peak)
{
    const bool up = r.getHeight() > r.getWidth();
    const float len = up ? r.getHeight() : r.getWidth(), pitch = std::max (3.0f, t.s (6)), on = pitch * 0.67f;
    const int n = std::max (4, (int) (len / pitch));
    const float step = len / (float) n;
    constexpr float amber = 0.75f, red = 0.875f;   // (MeterScale.h: -6 dB and 0 dB)
    const int lit = juce::roundToInt (juce::jlimit (0.0f, 1.0f, level) * (float) n), held = juce::roundToInt (juce::jlimit (0.0f, 1.0f, peak) * (float) n) - 1;
    g.setColour (col::of (0x1a202a)); g.fillRect (r);
    for (int i = 0; i < n; ++i)
    {
        const float p = ((float) i + 0.5f) / (float) n;
        const auto s = up ? juce::Rectangle<float> (r.getX(), r.getBottom() - step * (float) (i + 1) + (step - on) * 0.5f, r.getWidth(), on)
                          : juce::Rectangle<float> (r.getX() + step * (float) i, r.getY(), on, r.getHeight());
        const auto bright = p >= red ? col::of (0xff5a5f) : p >= amber ? col::of (0xe9bd58) : col::of (0x27b8ee).interpolatedWith (col::of (0x4aa2db), p / amber);
        const auto dark = p >= red ? col::of (0x492f3a) : p >= amber ? col::of (0x453f2e) : col::of (0x1d4456).interpolatedWith (col::of (0x274c49), p / amber);
        g.setColour (i < lit ? bright : i == held && held > 0 ? bright.interpolatedWith (pc (0xffffffff), 0.5f) : dark);
        g.fillRect (s);
    }
}

void inputMeter (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float level, float hold, float threshold)
{
    g.setColour (col::of (0x10171f)); g.fillRoundedRectangle (r, t.s (2));
    const auto in = r.reduced (1.0f); const float w = in.getWidth() * juce::jlimit (0.0f, 1.0f, level);
    if (w > 1)
    {
        juce::ColourGradient c (col::of (0x35c9ef), in.getX(), 0, col::of (0xefd075), in.getX() + w, 0, false); c.addColour (0.8, col::of (0x35c9ef));
        g.setGradientFill (c); const float step = std::max (4.0f, t.s (7)), on = step * 5.0f / 7.0f;
        for (float x = 0; x < w; x += step) g.fillRect (in.getX() + x, in.getY(), std::min (on, w - x), in.getHeight());
    }
    if (hold > 0.0f) { g.setColour (col::of (0xe8edf1)); g.fillRect (in.getX() + in.getWidth() * std::min (1.0f, hold) - 1.0f, in.getY(), 2.0f, in.getHeight()); }
    if (threshold >= 0.0f) { g.setColour (col::record); g.fillRect (in.getX() + in.getWidth() * std::min (1.0f, threshold) - 1.0f, in.getY(), 2.0f, in.getHeight()); }
    border (g, r, t.s (2), hair (t), col::of (0x374653));
}
void listRow (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, bool on, bool odd)
{
    if (on) { g.setColour (col::rowOn); g.fillRoundedRectangle (r, t.s (2)); border (g, r, t.s (2), hair (t), col::rowOnEdge); return; }
    juce::ignoreUnused (odd);
    g.setColour (col::of (0x18202a)); g.fillRect (r);
    g.setColour (col::of (0x121820)); g.fillRect (r.removeFromBottom (hair (t)));
}

void graph (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, int columns, int rows)
{
    g.setColour (col::graph); g.fillRoundedRectangle (r, t.s (3));
    g.setColour (col::of (0x263442));
    for (int i = 1; i < columns; ++i) g.fillRect (std::round (r.getX() + r.getWidth() * (float) i / (float) columns), r.getY() + 1, 1.0f, r.getHeight() - 2);
    for (int i = 1; i < rows; ++i) g.fillRect (r.getX() + 1, std::round (r.getY() + r.getHeight() * (float) i / (float) rows), r.getWidth() - 2, 1.0f);
    border (g, r, t.s (3), hair (t), col::graphEdge);
}

void trace (juce::Graphics& g, const juce::Path& p, const Tokens& t, juce::Colour c)
{
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (std::max (1.6f, t.s (2.2f)), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void graphName (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& s)
{
    paint::text (g, s, r.withHeight (t.s (18)).translated (t.s (8), t.s (4)).withTrimmedRight (t.s (14)), t.label (css (11)), col::of (0xaebcc9), juce::Justification::centredLeft);
}
void adsr (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, float a, float d, float s, float rel, juce::Colour c, const juce::String& name)
{
    if (r.getHeight() < t.s (16)) return;
    graph (g, r, t, 8, 4); graphName (g, r, t, name);
    const auto in = r.reduced (t.s (4), t.s (6)).withTrimmedTop (r.getHeight() > t.s (60) ? t.s (12) : 0.0f);
    const float hold = 0.25f * std::max (0.05f, a + d + rel), all = a + d + hold + rel;
    auto at = [&] (float sec, float lv) { return juce::Point<float> (in.getX() + in.getWidth() * sec / all, in.getBottom() - in.getHeight() * lv); };
    const juce::Point<float> q[] = { at (0, 0), at (a, 1), at (a + d, s), at (a + d + hold, s), at (all, 0) };
    juce::Path p; p.startNewSubPath (q[0]); for (int i = 1; i < 5; ++i) p.lineTo (q[i]);
    trace (g, p, t, c);
    for (int i = 1; i < 4; ++i) { const float e = t.s (2.6f); g.setColour (c.interpolatedWith (pc (0xffffffff), 0.6f)); g.fillEllipse (q[i].x - e, q[i].y - e, e * 2, e * 2); }
}
void pageTitle (juce::Graphics& g, juce::Rectangle<float> r, const Tokens& t, const juce::String& title, const juce::String& after)
{
    if (r.getWidth() < 8) return;
    const auto f = t.label (css (17)); const float w = juce::GlyphArrangement::getStringWidth (f, title);
    paint::text (g, title, r, w > r.getWidth() ? f.withHorizontalScale (std::max (0.6f, r.getWidth() / w)) : f, col::of (0x45c8f0), juce::Justification::centredLeft);
    const auto rest = r.withTrimmedLeft (w + t.s (6)); const auto sf = t.label (css (12));
    if (after.isNotEmpty() && juce::GlyphArrangement::getStringWidth (sf, after) <= rest.getWidth()) paint::text (g, after, rest, sf, col::soft, juce::Justification::centredLeft);
}
}
