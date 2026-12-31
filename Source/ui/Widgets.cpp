// Paula's Revenge - black & white bevelled widgets
#include "Widgets.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
float Theme::px = 3.0f;
Theme::Skin Theme::skin;

namespace
{
    Theme::Palette pal;
}

void Theme::wear()
{
    scheme::active = ! scheme::current().original();
    Skin k;
    //                  paper         panel         light         shadow        ink           pressed       faint         hover         edge          pressedInk
    // POLAR: gunmetal slate plates, embossed keys, a lit-blue key that's on (white on it)
    pal = { pc (0xff101721), pc (0xff151a22), pc (0xff2d3440), pc (0xff0b0e13), pc (0xffdce4ee), pc (0xff1a64b8), pc (0xff9aa6b7), pc (0xff343b48), pc (0xff0b0e13), pc (0xffffffff) };
    k.bg = scheme::as (scheme::Grid, 0xff101721); k.text = pc (0xffdce6ee); k.dim = scheme::as (scheme::RowNum, 0xff6f8ba0); k.stripe = scheme::as (scheme::Beat, 0xff18212b);
    k.band = pc (0xff1d2833); k.cursor = pc (0xff174052); k.cursorEdge = scheme::as (scheme::Accent, 0xff34c2ed); k.rule = pc (0xff263442);   // (PW.7: the approved design's)
    k.hot = pc (0xffff5971); k.specBar = pc (0xff2fc8ff);
    k.accentSel = pc (0xff2fc8ff); k.accentMod = pc (0xffb08dff); k.accentRec = pc (0xffff5c7a);
    k.washA = pc (0xff1a2029); k.washB = pc (0xff1a2029);
    k.amber = pc (0xffffbf4a); k.slot = pc (0xff0e1117); k.bezel = pc (0xff0b0e13); k.accentB = pc (0xff9fe9ff);
    k.disabledInk = pc (0xff5b6574); k.well = pc (0xff171b23); k.wellTop = pc (0xff191d25);
    // cool and glowing: cyan, azure, teal, violet, ice, mint, pink, amber
    const juce::uint32 v[8] = { 0xff2fd0ff, 0xff6a9bff, 0xff35e3bd, 0xffb08dff, 0xff9fe9ff, 0xff46e08f, 0xffff6fb8, 0xffffc04a };
    for (int i = 0; i < 8; ++i) k.track[i] = scheme::track (i, v[i]);
    for (int i = 8; i < 16; ++i) k.track[i] = k.track[i - 8];   // (tracks 9-16: the same colours as 1-8)
    if (scheme::active) for (int i = 8; i < 16; ++i) k.track[i] = scheme::track (i, k.track[i].getARGB());   // (PW.9: a scheme has sixteen)
    skin = k;
    // the chrome colours everything else draws with
    paper = pal.paper; panel = pal.panel; light = pal.light; shadow = pal.shadow; ink = pal.ink;
    pressed = pal.pressed; faint = pal.faint; stripe = k.stripe; band = k.band;
}

void Theme::bevel (juce::Graphics& g, juce::Rectangle<float> r, bool raised, float t) { bevel (g, r, raised, t, lightPalette()); }
void Theme::panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title) { panelBox (g, r, title, lightPalette()); }

const Theme::Palette& Theme::lightPalette() { if (pal.ink.isTransparent()) wear(); return pal; }
const Theme::Palette& Theme::darkPalette()  { return lightPalette(); }
const Theme::Palette& Theme::palFor (const juce::Component&) { return lightPalette(); }

void Theme::bevel (juce::Graphics& g, juce::Rectangle<float> r, bool raised, float, const Palette&)
{
    // a fine rounded line, on whole screen pixels: crisp at any size
    r = juce::Rectangle<float> (snap (r.getX()), snap (r.getY()), snap (r.getWidth()), snap (r.getHeight()));
    const float hair = 1.0f / deviceScale;
    g.setColour (juce::Colour (raised ? 0xff465561 : 0xff3f4857)); g.drawRoundedRectangle (r.reduced (hair * 0.5f), std::min (modern::live().s (3), r.getHeight() * 0.5f), hair);
}

void Theme::paintBackground (juce::Graphics& g, juce::Rectangle<int> area)
{
    // a soft wash: deep purple top left, navy to the right, near black below - made once for the size, then just drawn
    static juce::Image img;
    static juce::Rectangle<int> made;
    static juce::uint32 madeFor = 0;
    const float sc = std::max (1.0f, deviceScale);
    const auto key = skin.washA.getARGB() ^ (skin.washB.getARGB() << 1) ^ skin.bg.getARGB();
    if (img.isNull() || made != area || madeFor != key)
    {
        const int w = std::max (1, (int) std::ceil (area.getWidth() * sc)), h = std::max (1, (int) std::ceil (area.getHeight() * sc));
        img = juce::Image (juce::Image::RGB, w, h, false);
        juce::Graphics ig (img);
        ig.setColour (paper);
        ig.fillAll();
        juce::ColourGradient a (skin.washA, 0.0f, 0.0f, skin.washA.withAlpha (0.0f), (float) w * 0.7f, (float) h * 0.9f, true);
        ig.setGradientFill (a); ig.fillAll();
        juce::ColourGradient b (skin.washB, (float) w, 0.0f, skin.washB.withAlpha (0.0f), (float) w * 0.25f, (float) h * 0.8f, true);
        ig.setGradientFill (b); ig.fillAll();
        made = area; madeFor = key;
    }
    // (made at the screen's own size, so it's a straight copy - only the part being repainted)
    if (sc == 1.0f) g.drawImageAt (img, area.getX(), area.getY());
    else g.drawImageTransformed (img, juce::AffineTransform::scale (1.0f / sc).translated ((float) area.getX(), (float) area.getY()));
}

// ---------------------------------------------------------------- (v1.01) MUTATOR and POLAR's materials
void Theme::softGlow (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour c, float size, float alpha)
{
    const int rings = 6;
    for (int k = rings; k >= 1; --k)
    {
        const float t = (float) k / (float) rings;
        g.setColour (c.withAlpha (alpha * (1.0f - t) * 0.35f));
        g.fillRoundedRectangle (r.expanded (size * t), radius + size * t);
    }
}

void Theme::customWell (juce::Graphics& g, juce::Rectangle<float> r, float rad)
{
    const float hair = 1.0f / deviceScale;
    const auto& K = skin;
    // POLAR: a sunken well - a hard dark edge, a shadow under its top lip, light caught along its foot
    g.setColour (K.wellTop);
    g.fillRoundedRectangle (r, rad);
    g.setColour (juce::Colour (0xff0a0c10));
    g.drawRoundedRectangle (r.reduced (hair * 0.5f), rad, hair);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (r.getX() + rad, r.getBottom() + hair, r.getWidth() - rad * 2, hair);
    const float sh = std::min (r.getHeight() * 0.4f, px * 2.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.45f), 0, r.getY(), juce::Colours::transparentBlack, 0, r.getY() + sh, false));
    g.fillRoundedRectangle (r.withHeight (sh + rad).reduced (hair, hair), rad);
}

void Theme::customKey (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool down, bool over, juce::Colour accent, bool angled)
{
    const auto& K = skin;
    const float hair = 1.0f / deviceScale;
    const bool rec = accent == K.accentRec, mod = accent == K.accentMod;
    // POLAR: embossed slate keys; on = the lit-blue face with a cyan glow (red for recording)
    const float rad = std::min (px * 1.0f, r.getHeight() * 0.5f);
    const float slant = angled ? std::min (px * 3.3f, r.getWidth() * 0.2f) : 0.0f;
    juce::Path face;
    if (angled)
    {
        face.startNewSubPath (r.getX() + slant, r.getY());
        face.lineTo (r.getRight(), r.getY());
        face.lineTo (r.getRight() - slant, r.getBottom());
        face.lineTo (r.getX(), r.getBottom());
        face.closeSubPath();
        face = face.createPathWithRoundedCorners (rad);
    }
    else face.addRoundedRectangle (r, rad);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillPath (face, juce::AffineTransform::translation (0, px * 0.6f));
    if (on)
    {
        const auto glowC = rec ? K.accentRec : K.accentSel;
        if (! angled) softGlow (g, r, rad, glowC, px * 3.5f, 0.65f);
        else
            for (int k = 5; k >= 1; --k)
            {
                g.setColour (glowC.withAlpha (0.07f * (float) (6 - k)));
                g.fillPath (face, juce::AffineTransform::scale (1.0f + 0.012f * k, 1.0f + 0.10f * k, r.getCentreX(), r.getCentreY()));
            }
        juce::ColourGradient cg (rec ? juce::Colour (0xffe2506d) : juce::Colour (0xff2f8fe0), 0, r.getY(),
                                 rec ? juce::Colour (0xffa8304a) : juce::Colour (0xff14508f), 0, r.getBottom(), false);
        if (! rec) cg.addColour (0.5, juce::Colour (0xff1a64b8));
        g.setGradientFill (cg);
        g.fillPath (face);
        if (angled)
        {
            // a short glowing ice line along its foot
            const float w = r.getWidth() * 0.6f;
            const float lh = std::max (hair, px * 0.35f);   // (right on the foot: clear of the label)
            g.setColour (K.accentB.withAlpha (0.35f));
            g.fillRect (r.getCentreX() - w * 0.5f, r.getBottom() - lh * 2.5f, w, lh * 2.5f);
            g.setColour (K.accentB);
            g.fillRect (r.getCentreX() - w * 0.5f, r.getBottom() - lh, w, lh);
        }
    }
    else
    {
        juce::ColourGradient cg (juce::Colour (down ? 0xff262c37 : over ? 0xff434b5a : 0xff3a4250), 0, r.getY(), juce::Colour (0xff262c37), 0, r.getBottom(), false);
        cg.addColour (0.5, juce::Colour (down ? 0xff242a34 : over ? 0xff353d4a : 0xff2d3440));
        g.setGradientFill (cg);
        g.fillPath (face);
    }
    g.setColour (juce::Colour (0xff0d1015));
    g.strokePath (face, juce::PathStrokeType (hair));
    if (! angled)
    {
        g.setColour (juce::Colours::white.withAlpha (on ? 0.22f : 0.10f));
        g.fillRect (r.getX() + rad, r.getY() + hair, r.getWidth() - rad * 2, hair);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRect (r.getX() + rad, r.getBottom() - hair * 2, r.getWidth() - rad * 2, hair);
    }
}

void Theme::panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const Palette&)
{
    // (PW.7) the approved module: its heading centred between two fading rules
    const auto& T = modern::live();
    modern::polar::module (g, r, T);
    if (title.isNotEmpty()) modern::polar::moduleHeading (g, r.withHeight (px * 11).reduced (T.s (9), 0), T, title.toUpperCase());
}

bool Theme::outlined()
{
    return lightPalette().panel.getPerceivedBrightness() < 0.45f;
}

// ---------------------------------------------------------------------------
PixButton::PixButton (const juce::String& buttonText, bool toggle) : juce::Button (buttonText)
{
    setClickingTogglesState (toggle);
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

// ---- the pixel icons: 7 x 7, like a character
namespace
{
    const char* const kIcons[][7] = {
        { "", "", "", "", "", "", "" },
        { ".......", "###....", "#..####", "#.....#", "#.....#", "#.....#", "#######" },   // folder
        { "######.", "#.##..#", "#.##..#", "#.....#", "#.###.#", "#.###.#", "#######" },   // disk
        { "####...", "#..##..", "#...##.", "#....#.", "#....#.", "#....#.", "######." },   // page
        { ".#####.", "##...##", "....##.", "...##..", "...##..", ".......", "...##.." },   // ?
        { "..#....", ".##....", "######.", ".##...#", "..#...#", "......#", "..####." },   // undo
        { "....#..", "....##.", ".######", "#...##.", "#...#..", "#......", ".####.." },   // redo
        { ".#...#.", "###..#.", ".#...#.", ".#..###", ".#...#.", ".#...#.", ".#...#." },   // faders
        { "......#", "....#.#", "....#.#", "..#.#.#", "..#.#.#", "#.#.#.#", "#.#.#.#" },   // spectrum
        { "..#....", ".#.#...", ".#..#..", "#....#.", "#.....#", ".......", "#######" },   // envelope
        { "#.....#", ".#...#.", "..#.#..", "...#...", "...#...", "..###..", ".#####." },   // antenna
        { "###....", ".......", "..####.", ".......", "####...", ".......", "...####" },   // arrange
        { "..###..", ".#...#.", "#..#..#", "#..#..#", "#.....#", ".#...#.", "..###.." },   // knob
        { ".###...", "#...#..", "#...#..", "#...#..", ".###...", "....##.", ".....##" },   // search
    };
}

void PixButton::drawIcon (juce::Graphics& g, Icon icon, float x, float y, float px, juce::Colour c)
{
    const auto& rows = kIcons[(int) icon];
    juce::RectangleList<float> cells;
    for (int r = 0; r < 7; ++r)
        for (int k = 0; rows[r][k] != 0; ++k)
            if (rows[r][k] == '#')
            {
                const float x0 = Theme::snap (x + k * px), x1 = Theme::snap (x + (k + 1) * px);
                const float y0 = Theme::snap (y + r * px), y1 = Theme::snap (y + (r + 1) * px);
                cells.addWithoutMerging ({ x0, y0, x1 - x0, y1 - y0 });
            }
    g.setColour (c);
    g.fillRectList (cells);
}

// (mixer stage 6) "prvBadge": a short mark in the key's top-right corner - an insert's A (automated) / M (modulated) - on an accent pill,
// big enough to read (at least 11 px), dark type on it for contrast
void PixButton::paintBadge (juce::Graphics& g, juce::Rectangle<float> b) const
{
    if (! getProperties().contains ("prvBadge")) return;
    paintKeyBadge (g, b, getProperties()["prvBadge"].toString(), modern::live().accent);
}

void paintKeyBadge (juce::Graphics& g, juce::Rectangle<float> b, const juce::String& text, juce::Colour acc)
{
    if (text.isEmpty()) return;
    const float h = juce::jlimit (13.0f, 24.0f, b.getHeight() * 0.55f);
    const juce::Font f (juce::FontOptions (h * 0.86f, juce::Font::bold));
    const float w = juce::GlyphArrangement::getStringWidth (f, text) + h * 0.6f;
    const auto pill = juce::Rectangle<float> (b.getRight() - w - h * 0.15f, b.getY() + h * 0.12f, w, h);
    g.setColour (acc);
    g.fillRoundedRectangle (pill, h * 0.3f);
    g.setColour (acc.getPerceivedBrightness() > 0.55f ? juce::Colour (0xff1a1a1a) : juce::Colours::white);
    g.setFont (f);
    g.drawText (text, pill, juce::Justification::centred, false);
}

void PixButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    // (UI-2) MUTATOR / POLAR on the main window: the modern key (or the angled view tab)
    const auto& t = modern::live();
    modern::State st; st.enabled = isEnabled(); st.hover = over; st.pressed = down;
    st.focus = hasKeyboardFocus (false);   // (Feature Update 5: drawn apart from selection)
    const auto u = getButtonText().toUpperCase();
    auto kind = modern::KeyKind::Normal;
    if (getProperties().contains ("prvKind")) kind = (modern::KeyKind) (int) getProperties()["prvKind"];
    else if (u.contains ("REC") || u.contains ("EDIT") || u.contains ("ARM")) kind = modern::KeyKind::Record;
    else if (u.contains ("LEARN") || u.contains ("MODUL") || u.startsWith ("MOD")) kind = modern::KeyKind::Secondary;
    const float th = getProperties().contains ("prvTextH") ? (float) getProperties()["prvTextH"] : 0.0f;
    // "prvShort": a shorter modern label for the same command (LOOP SECT, x2); the retro label is unchanged
    auto text = modern::symbols (getProperties().contains ("prvShort") ? getProperties()["prvShort"].toString() : getButtonText());
    if (getProperties().contains ("prvPlain"))
    {
        // (PW.7) the footer's AUDIO: words with a small arrow, no box
        auto r = getLocalBounds().toFloat().reduced (t.s (4), 0);
        const auto ar = r.removeFromRight (t.s (9)); const auto ce = ar.getCentre(); const float q = t.s (2.6f);
        const auto c = st.hover ? modern::polar::col::of (0xbaf3ff) : t.text;
        modern::paint::textFit (g, text, r, t, false, c, juce::Justification::centredLeft, t.s (modern::polar::css (14)));
        juce::Path v; v.startNewSubPath (ce.x - q, ce.y - q * 0.4f); v.lineTo (ce.x, ce.y + q * 0.6f); v.lineTo (ce.x + q, ce.y - q * 0.4f);
        g.setColour (c.withAlpha (0.7f)); g.strokePath (v, juce::PathStrokeType (std::max (1.0f, t.s (1.4f))));
        return;
    }
    if (getProperties().contains ("prvDropdown"))
    {
        modern::paint::dropdown (g, getLocalBounds().toFloat().reduced (t.s (1)), t, text, st);
        return;
    }
    if (text == "-") text = juce::String::fromUTF8 ("\xe2\x88\x92");
    const auto b = getLocalBounds().toFloat().reduced (t.s (1));
    // (UI-4) a key that draws its own face (the drum pads): its decorate draws the modern face itself
    if (decorate && getProperties().contains ("prvOwnFace")) { decorate (g, b, Theme::palFor (*this)); return; }
    // (POLAR Design A R2) "prvRect": the bottom row's keys with straight sides - the key's own lit face when on
    if (getProperties().contains ("prvTab") && getProperties().contains ("prvRect")) modern::paint::key (g, b, t, text, getToggleState(), modern::KeyKind::Normal, st, th);
    else if (getProperties().contains ("prvTab")) modern::paint::tab (g, b, t, text, getToggleState(), st);
    else if (getProperties().contains ("prvLeft"))   // (PW.7: a small window's answers: their words from the left)
    {
        modern::paint::key (g, b, t, {}, getToggleState(), kind, st, th);
        modern::paint::textFit (g, text, b.reduced (t.s (10), 0), t, false, getToggleState() || st.hover ? modern::polar::col::of (0xdff7ff) : t.text, juce::Justification::centredLeft, th > 0 ? th : t.s (modern::polar::css (13.5f)));
    }
    else modern::paint::key (g, b, t, text, getToggleState(), kind, st, th);
    paintBadge (g, b);
    return;
}

// ---------------------------------------------------------------------------
NumberBox::NumberBox (const juce::String& l, int minV, int maxV, int v) : label (l), lo (minV), hi (maxV), value (v)
{
    addAndMakeVisible (minus);
    addAndMakeVisible (plus);
    minus.setRepeatSpeed (350, 60);
    plus.setRepeatSpeed (350, 60);
    minus.onClick = [this] { setValue (value - 1, true); };
    plus.onClick  = [this] { setValue (value + 1, true); };
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

void NumberBox::setValue (int v, bool notify)
{
    v = juce::jlimit (lo, hi, v);
    if (v == value) { return; }
    value = v;
    repaint();
    if (notify && onChange) onChange (value);
}

float NumberBox::labelWidth (float px) const
{
    return compact ? PixelFont::textWidth (label.trim(), px) + px : px * PixelFont::kCellW * labelChars;
}

int NumberBox::preferredWidth (float px) const
{
    if (compact)
        return (int) std::ceil (labelWidth (px) + px * PixelFont::kCellW * valueChars + px * 3 + 2 * (px * 5 + 7) + px);
    return (int) std::ceil (px * PixelFont::kCellW * (labelChars + valueChars + 1) + 2 * (px * 9) + px * 4);
}

void NumberBox::resized()
{
    const auto& t = modern::live();
    auto r = getLocalBounds().toFloat();
    r.removeFromLeft (modernLabelW >= 0 ? modernLabelW : juce::GlyphArrangement::getStringWidth (t.label (modern::polar::css (11)), t.caps (label.trim())) + t.s (5));
    minus.setVisible (! noSteppers); plus.setVisible (! noSteppers);
    if (noSteppers) { minus.setBounds ((int) r.getX(), 0, 0, 0); valueArea = r.reduced (0, t.s (1)); return; }
    const float bw = std::min (r.getHeight() * 1.0f, r.getWidth() * 0.32f);
    minus.setBounds (r.removeFromLeft (bw).toNearestInt());
    plus.setBounds (r.removeFromRight (bw).toNearestInt());
    valueArea = r.reduced (t.s (3), t.s (1));
    return;
}

void NumberBox::paint (juce::Graphics& g)
{
    const auto& t = modern::live();
    auto r = getLocalBounds().toFloat();
    const float lw = noSteppers ? valueArea.getX() : (float) minus.getX();
    const float px = noSteppers ? 13.0f : 11.0f, vh = modern::polar::keyTextFor (valueArea, t);
    modern::paint::text (g, t.caps (label.trim()), r.withWidth (lw), t.label (modern::polar::css (px)), isEnabled() ? noSteppers ? modern::polar::col::of (0xa3b0bc) : t.fieldLabel : t.disabledText, juce::Justification::centredLeft);
    modern::polar::field (g, valueArea, t);
    const auto vf = noSteppers ? t.label (modern::polar::css (13)) : t.mono (std::min (vh, valueArea.getHeight() / t.scale * 0.6f));
    auto shown = vf; const juce::String s = format (value); if (const float w = juce::GlyphArrangement::getStringWidth (vf, s), room = valueArea.getWidth() - 3; w > room && room > 3) shown = vf.withHeight (vf.getHeight() * room / w);
    modern::paint::text (g, s, valueArea, shown, isEnabled() ? modern::polar::col::of (0xf3f6f7) : t.disabledText, juce::Justification::centred);
    return;
}

void NumberBox::mouseDown (const juce::MouseEvent& e)
{
    dragStart = value;
    if (onRightClick && e.mods.isPopupMenu()) onRightClick();
}

void NumberBox::mouseDrag (const juce::MouseEvent& e)
{
    if (! valueArea.contains (e.mouseDownPosition)) return;
    if (onRightClick && e.mods.isPopupMenu()) return;   // (a right-click's drag moves nothing)
    // calm: one step per ~4 font pixels of movement; Shift = finer still and single steps
    const bool fine = e.mods.isShiftDown();
    const int pixelsPerStep = std::max (3, juce::roundToInt (Theme::px * (fine ? 8.0f : 4.0f)));
    const int steps = -e.getDistanceFromDragStartY() / pixelsPerStep;
    setValue (dragStart + steps * (! fine && hi - lo > 300 ? 4 : 1), true);
}

void NumberBox::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! allowTyping || ! valueArea.contains (e.position)) return;
    auto* w = new juce::AlertWindow (label.trim(), typeHint.isNotEmpty() ? typeHint : "Type a value (" + juce::String (lo) + " to " + juce::String (hi) + ")", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("v", parse ? format (value) : juce::String (value));
    w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<NumberBox> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto t = w->getTextEditorContents ("v").trim();
        if (safe->parse) { if (t.containsAnyOf ("0123456789") || t.containsIgnoreCase ("INF")) safe->setValue (safe->parse (t), true); }
        else if (t.containsAnyOf ("0123456789")) safe->setValue (t.getIntValue(), true);
    }), true);
}

void NumberBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    WheelSteps steps { wheelAccum, 6.0f };
    const int n = steps (w);
    wheelAccum = steps.accum;
    if (n != 0) setValue (value - n * wheelStep, true);   // wheel up = higher
}

// ---------------------------------------------------------------------------
PixSlider::PixSlider (const juce::String& l) : label (l)
{
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
}

juce::Rectangle<float> PixSlider::trough() const
{
    if (rangeLook) { const auto& T = modern::live(); auto r = getLocalBounds().toFloat(); r.removeFromLeft (label.isEmpty() ? T.s (7) : modern::polar::wordsW (T, label.toUpperCase(), 13) + T.s (16)); r.removeFromRight (T.s (46)); return r.expanded (Theme::px, 0); }
    return getLocalBounds().toFloat().reduced (modern::live().s (3) - 0.0f, 0).expanded (Theme::px, 0);
}

void PixSlider::setValue (float v, bool notify)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    if (std::abs (v - value) < 1e-6f) return;
    value = v;
    repaint();
    if (notify && onChange) onChange (value);
}

juce::StringArray PixSlider::knobLines (const juce::String& label, float width, float px)
{
    // the name in one line if it fits, else two (split at the space that leaves the longer line shortest)
    juce::StringArray out;
    if (PixelFont::labelWidth (label, px) <= width || ! label.containsChar (' ')) { out.add (label); return out; }
    int best = -1; float bestW = 1.0e9f;
    for (int i = 0; i < label.length(); ++i)
        if (label[i] == ' ')
        {
            const float w = std::max (PixelFont::labelWidth (label.substring (0, i), px), PixelFont::labelWidth (label.substring (i + 1), px));
            if (w < bestW) { bestW = w; best = i; }
        }
    out.add (label.substring (0, best)); out.add (label.substring (best + 1));
    return out;
}

float PixSlider::moduleTextH (float dialPixels)
{
    // (MF-006 R2) the name and value under a module knob: 18 units at the concept's medium knob, a little larger with a large
    // dial, never under 17 (big and readable: the owner's direction)
    const float u = dialPixels / std::max (0.01f, modern::live().scale);
    return juce::jlimit (17.0f, 20.0f, 13.6f + u * 0.07f);
}

PixSlider::PolarDial PixSlider::polarDial() const
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    PolarDial o;
    auto r = getLocalBounds().toFloat();
    const float s = T.scale, W = r.getWidth(), H = r.getHeight(), most = P::dialArea (dialLimit > 0 ? dialLimit : P::dialMax()) * s;
    // the words: 14 px (12 where the room is small); a name that doesn't fit goes a little narrower, then on two lines
    float css = 14.0f;
    auto lay = [&]
    {
        o.textH = P::css (css); o.tagH = P::css (std::max (10.0f, css - 2.0f)); o.squeeze = 1.0f; o.lines.clear();
        const auto f = T.label (o.textH); const auto name = T.caps (label);
        const float w = juce::GlyphArrangement::getStringWidth (f, name);
        if (w <= W || w <= 0) { o.lines.add (name); return; }
        if (W / w >= 0.84f) { o.squeeze = W / w; o.lines.add (name); return; }
        auto words = juce::StringArray::fromTokens (name, " ", ""); juce::String a, b; float best = 1e9f;
        for (int k = 1; k < words.size(); ++k)
        {
            const auto x = words.joinIntoString (" ", 0, k), y = words.joinIntoString (" ", k);
            const float m = std::max (juce::GlyphArrangement::getStringWidth (f, x), juce::GlyphArrangement::getStringWidth (f, y));
            if (m < best) { best = m; a = x; b = y; }
        }
        if (a.isEmpty()) { o.lines.add (name); o.squeeze = std::max (0.62f, W / w); return; }
        o.lines.add (a); o.lines.add (b); o.squeeze = juce::jlimit (0.62f, 1.0f, W / best);
    };
    const bool tagged = modTag.isNotEmpty() || automated;
    float d = 0, tagRow = 0;
    for (float c : { 14.0f, 13.0f, 12.0f, 11.0f })
    {
        css = c; lay();
        const float row = css * 1.42f * s; tagRow = css * 1.2f * s;
        const float words = (showValue ? row : 0.0f) + row * (o.lines.size() > 1 ? 1.85f : 1.0f);
        d = std::min ({ most, W, H - words - tagRow - 2.0f * s });
        if (d < 46.0f * s && c <= 12.0f) { tagRow = 0; d = std::min ({ most, W, H - words - 1.0f }); }   // (no line for it: over the dial's open foot)
        if (d >= std::min (most, W) * 0.72f || c <= 11.0f) break;
    }
    d = std::max (10.0f, d);
    const float row = css * 1.42f * s, block = d + 2.0f * s + (showValue ? row : 0.0f) + row * (o.lines.size() > 1 ? 1.85f : 1.0f) + tagRow;
    float y = std::max (0.0f, (H - block) * 0.5f);
    o.dial = { (W - d) * 0.5f, y, d, d }; y += d + (tagRow > 0 ? 2.0f * s : 0.0f);
    if (showValue) { o.value = { 0, y, W, row }; y += row; }
    const float nh = row * (o.lines.size() > 1 ? 1.85f : 1.0f);
    o.name = { 0, y, W, nh }; y += nh;
    if (tagged) o.tag = tagRow > 0 ? juce::Rectangle<float> (0, y - 1.0f, W, tagRow) : juce::Rectangle<float> (0, o.dial.getBottom() - css * 1.05f * s, W, css * 1.1f * s);
    return o;
}

void PixSlider::paintPolarDial (juce::Graphics& g)
{
    namespace P = modern::polar;
    const auto& T = modern::live();
    const auto o = polarDial();
    const bool on = isEnabled();
    modern::State st; st.enabled = on; st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown(); st.focus = hasKeyboardFocus (false);
    P::knob (g, o.dial, T, value, false, steps > 1 ? steps : 0, st);
    const auto mc = modColour.isTransparent() ? T.mod : modColour;
    if (modDepth > 0.0f) P::ring (g, o.dial, T, value, std::min (1.0f, value + modDepth), -1.0f, T.mod);
    if (modLo >= 0.0f) P::ring (g, o.dial, T, modLo, modHi, modNow, on ? mc : mc.withAlpha (0.35f));
    auto fit = [&] (const juce::String& s, float h, float room) { auto f = T.label (h); const float w = juce::GlyphArrangement::getStringWidth (f, s); return w > room && w > 0 ? f.withHorizontalScale (std::max (0.6f, room / w)) : f; };
    if (showValue) { const auto vt = format (value); modern::paint::text (g, vt, o.value, fit (vt, o.textH, o.value.getWidth()), on ? P::col::value : T.disabledText, juce::Justification::centred); }
    const float lh = o.name.getHeight() / (float) std::max (1, o.lines.size()); int k = 0;
    for (const auto& l : o.lines)
        modern::paint::text (g, l, o.name.withY (o.name.getY() + lh * (float) k++).withHeight (lh), T.label (o.textH).withHorizontalScale (o.squeeze), on ? T.text : T.disabledText, juce::Justification::centred);
    if (! o.tag.isEmpty())
    {
        const juce::String s = (automated ? juce::String ("AUTO") : juce::String()) + (automated && modTag.isNotEmpty() ? "  " : "") + modTag;
        const auto f = fit (s, o.tagH, o.tag.getWidth());
        const float w = std::min (o.tag.getWidth(), juce::GlyphArrangement::getStringWidth (f, s)), wa = automated ? juce::GlyphArrangement::getStringWidth (f, modTag.isNotEmpty() ? "AUTO  " : "AUTO") : 0.0f;
        auto a = o.tag.withSizeKeepingCentre (w + 2.0f, o.tag.getHeight());
        if (o.tag.getY() < o.dial.getBottom()) { g.setColour (juce::Colour (0xff1b212b).withAlpha (0.88f)); g.fillRoundedRectangle (a.expanded (2.0f, 0), 2.0f); }
        if (automated) modern::paint::text (g, "AUTO", a.removeFromLeft (wa), f, juce::Colour (0xffffc45c), juce::Justification::centredLeft);
        if (modTag.isNotEmpty()) modern::paint::text (g, modTag, a, f, mc, juce::Justification::centredLeft);
    }
}

void PixSlider::paint (juce::Graphics& g)
{
    if (knob && ! fader) { paintPolarDial (g); return; }
    if (! knob && ! fader)
    {
        // (PW.7) a setting on a line of its own: its name and value in a box, the amount along the box's foot (as the mixer's sends and PAN)
        namespace P = modern::polar; const auto& T = modern::live();
        if (rangeLook)
        {
            const auto t = trough().reduced (Theme::px, 0); const auto f = T.label (P::css (13)); const bool en = isEnabled();
            modern::paint::text (g, label.toUpperCase(), getLocalBounds().toFloat(), f, en ? T.text : T.disabledText, juce::Justification::centredLeft);
            modern::paint::text (g, format (value), getLocalBounds().toFloat(), f, en ? P::col::value : T.disabledText, juce::Justification::centredRight);
            const float h = std::max (4.0f, T.s (7)), x = t.getX() + t.getWidth() * juce::jlimit (0.0f, 1.0f, value);
            const auto line = t.withSizeKeepingCentre (t.getWidth(), h);
            g.setColour (P::col::of (0x3b3b3b)); g.fillRoundedRectangle (line, h * 0.5f); g.setColour (P::col::of (0x858585)); g.drawRoundedRectangle (line.reduced (0.5f), h * 0.5f, 1.0f);
            const auto c = P::col::of (0xb291f5).withMultipliedAlpha (en ? 1.0f : 0.4f);
            g.setColour (c); g.fillRoundedRectangle (line.withRight (std::max (line.getX() + h, x)), h * 0.5f);
            g.fillEllipse (juce::Rectangle<float> (T.s (16), T.s (16)).withCentre ({ x, t.getCentreY() }));
            return;
        }
        const auto r = getLocalBounds().toFloat().reduced (0.5f, 1.0f);
        P::field (g, r, T, false);
        if (isMouseOverOrDragging() && isEnabled()) { g.setColour (P::col::of (0x77b8cf)); g.drawRoundedRectangle (r.reduced (0.5f), T.s (3), 1.0f); }
        const auto in = r.reduced (T.s (3), T.s (2)); const float h = std::max (2.0f, T.s (2.5f));
        const auto line = in.withTop (in.getBottom() - h);
        const float at = line.getX() + line.getWidth() * juce::jlimit (0.0f, 1.0f, value), from = bipolar ? line.getCentreX() : line.getX();
        g.setColour (P::col::of (0x3dc6f2).withAlpha (isEnabled() ? 0.95f : 0.35f)); g.fillRect (std::min (from, at), line.getY(), std::max (1.0f, std::abs (at - from)), h);
        if (modLo >= 0.0f)
        {
            const auto mc = modColour.isTransparent() ? T.mod : modColour;
            g.setColour (mc); g.fillRect (line.getX() + line.getWidth() * modLo, line.getY() - h - 1.0f, std::max (2.0f, line.getWidth() * (modHi - modLo)), h);
            if (modNow >= 0.0f) { g.setColour (juce::Colours::white); g.fillRect (line.getX() + line.getWidth() * juce::jlimit (0.0f, 1.0f, modNow) - 1.0f, line.getY() - h - 2.0f, 2.0f, h + 2.0f); }
        }
        const auto f = T.label (std::min (P::css (12), r.getHeight() / T.scale * 0.66f));
        auto a = r.reduced (T.s (6), 0).withTrimmedBottom (T.s (2));
        const auto vt = format (value), nm = label.toUpperCase(); const float vw = juce::GlyphArrangement::getStringWidth (f, vt), nw = juce::GlyphArrangement::getStringWidth (f, nm), room = a.getWidth() - T.s (5);
        const auto ff = vw + nw > room && room > 0 ? f.withHorizontalScale (std::max (0.62f, room / (vw + nw))) : f;
        modern::paint::text (g, vt, a, ff, isEnabled() ? P::col::value : T.disabledText, nm.isEmpty() ? juce::Justification::centred : juce::Justification::centredRight);
        if (nm.isNotEmpty()) modern::paint::text (g, nm, a, ff, isEnabled() ? T.text : T.disabledText, juce::Justification::centredLeft);
        return;
    }
    if (! knob && ! fader)
    {
        modern::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
        const auto& T = modern::live();
        auto r = getLocalBounds().toFloat();
        if (! getProperties().contains ("prvModern"))
        {
            // (Beta 2) a slider on a page (the mixer's effects, editors): its name left, its value right, the slider between -
            // the same proportions as the retro skins', so nothing it said is lost
            const float pxl = Theme::px;
            auto lab = r.removeFromLeft (pxl * PixelFont::kCellW * labelChars);
            auto val = r.removeFromRight (pxl * PixelFont::kCellW * valueChars);
            const auto lf = T.labelLight (std::min (r.getHeight() * 0.62f, pxl * 7.0f));
            juce::String name = T.caps (label);
            while (name.length() > 3 && juce::GlyphArrangement::getStringWidth (lf, name) > lab.getWidth() - pxl) name = name.dropLastCharacters (1);
            modern::paint::text (g, name, lab, lf, isEnabled() ? T.muted : T.disabledText, juce::Justification::centredLeft, T.letterSpacing);
            auto vf = T.mono (std::min (r.getHeight() * 0.62f, pxl * 7.0f));
            const auto vt = format (value);
            const float vw = juce::GlyphArrangement::getStringWidth (vf, vt);
            if (vw > val.getWidth() - pxl) vf = T.mono (std::max (pxl * 4.0f, vf.getHeight() * (val.getWidth() - pxl) / vw));
            modern::paint::text (g, vt, val, vf, isEnabled() ? T.accent : T.disabledText, juce::Justification::centredRight);
        }
        modern::paint::hslider (g, r.reduced (T.s (10), 0), T, value, st);
        return;
    }
    const float px = Theme::px;
    // (UI-4) a fader on a modern synth page: the design system's channel and cap (no dB scale: these aren't levels in dB),
    // the modulation's live position as a dot beside it, the name under it - in the same rows as before
    const auto& T = modern::live();
    auto r = getLocalBounds().toFloat();
    const auto lines = knobLines (label, r.getWidth(), px);
    auto names = r.removeFromBottom (px * 9.5f * (float) lines.size());
    modern::State st; st.enabled = isEnabled(); st.hover = isMouseOverOrDragging(); st.pressed = isMouseButtonDown();
    const float w = std::min (r.getWidth(), px * 14.0f);
    const auto channel = r.withSizeKeepingCentre (w, r.getHeight()).reduced (0, px);
    modern::paint::fader (g, channel, T, value, -1.0f, st, false);
    if (modLo >= 0.0f)
        modern::paint::led (g, { channel.getRight() + px * 2.5f, channel.getBottom() - channel.getHeight() * modNow }, px * 2.2f, T, true, T.mod);
    for (const auto& line : lines)
        modern::paint::text (g, T.caps (line), names.removeFromTop (px * 9.5f), T.label (px * 7.0f),
                             isEnabled() ? T.text : T.disabledText, juce::Justification::centred, T.letterSpacing);
}

void PixSlider::setFromX (float x)
{
    auto t = trough().reduced (Theme::px);
    setValue ((x - t.getX()) / std::max (1.0f, t.getWidth()), true);
}

void PixSlider::paintModTag (juce::Graphics& g, juce::Rectangle<float> r)
{
    const auto& T = modern::live();
    const float h = r.getHeight() * 0.98f;
    auto f = T.label (h / T.scale);
    const juce::String s = (automated ? juce::String ("AUTO") : juce::String()) + (automated && modTag.isNotEmpty() ? "  " : "") + modTag;
    const float w = juce::GlyphArrangement::getStringWidth (f, s);
    if (w > r.getWidth() && w > 0) f = T.label (std::max (0.62f * h, h * r.getWidth() / w) / T.scale);
    const float wAuto = automated ? juce::GlyphArrangement::getStringWidth (f, modTag.isNotEmpty() ? "AUTO  " : "AUTO") : 0.0f, all = std::min (r.getWidth(), juce::GlyphArrangement::getStringWidth (f, s));
    auto a = r.withSizeKeepingCentre (all + 4.0f, r.getHeight());
    g.setColour (juce::Colour (0xff1b212b).withAlpha (0.85f)); g.fillRoundedRectangle (a, 2.0f);   // (over the dial's open foot: readable on anything)
    a.reduce (2.0f, 0);
    if (automated) modern::paint::text (g, "AUTO", a.removeFromLeft (wAuto), f, juce::Colour (0xffffc45c), juce::Justification::centredLeft);
    if (modTag.isNotEmpty()) modern::paint::text (g, modTag, a, f, modColour.isTransparent() ? T.mod : modColour, juce::Justification::centredLeft);
}

bool PixSlider::inRing (juce::Point<float> p) const
{
    if (! knob || fader) return false;
    const auto& T = modern::live();
    // (PW.7) the band the drawing puts its ring on: from the face's edge outwards
    if (! rotary && modLo < 0.0f) return false;
    const auto o = polarDial().dial; const float q = p.getDistanceFrom (o.getCentre()), rr = modern::polar::ringRadius (o.getWidth(), T);
    return q >= rr * 0.78f && q <= rr + T.s (8);
}

void PixSlider::mouseDown (const juce::MouseEvent& e)
{
    if (onRightClick && e.mods.isPopupMenu()) { rightDown = true; onRightClick(); return; }
    rightDown = false;
    ringDragging = onRingDrag != nullptr && knob && inRing (e.position);   // (MOD-V4 B: the ring - a modulation depth, not the value)
    ringFirst = ringDragging;
    if (ringDragging) return;
    if (onDragStart) onDragStart();
    // a click in the trough jumps there; dragging then moves relative to that, calmly (a knob: it only turns)
    if (! knob && trough().contains (e.position) && ! e.mods.isShiftDown()) setFromX (e.position.x);
    dragStartValue = value;
    DragReadout::show (*this, label + " " + format (value));
}

void PixSlider::mouseDrag (const juce::MouseEvent& e)
{
    if (rightDown) return;
    if (ringDragging)
    {
        const float total = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (Theme::px * 75.0f) * (e.mods.isShiftDown() ? 0.1f : 1.0f);
        const juce::String said = onRingDrag ? onRingDrag (total, ringFirst) : juce::String();
        if (said.isEmpty() && ringFirst)
        {
            // (no dock source here) the press turns the knob after all
            ringDragging = false;
            if (onDragStart) onDragStart();
            dragStartValue = value;
        }
        else
        {
            ringFirst = false;
            DragReadout::show (*this, said);
            repaint();
            return;
        }
    }
    auto t = trough().reduced (Theme::px);
    const float fine = e.mods.isShiftDown() ? 0.1f : 1.0f;   // Shift: fine
    if (fader)   // (a fader: up and down, its travel the length of the slot)
        setValue (dragStartValue - (float) e.getDistanceFromDragStartY() / std::max (1.0f, (float) getHeight() - Theme::px * 20.0f) * fine, true);
    else if (knob)   // (a knob: up turns it up, as far again sideways; 200 points a full turn)
        setValue (dragStartValue + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (Theme::px * (steps > 1 ? 18.0f * (float) std::min (steps, 12) : 75.0f)) * fine, true);
    else
        setValue (dragStartValue + e.getDistanceFromDragStartX() / std::max (1.0f, t.getWidth()) * fine, true);
    DragReadout::show (*this, label + " " + format (value));
}

void PixSlider::mouseUp (const juce::MouseEvent&) { DragReadout::hide(); ringDragging = false; }

void PixSlider::mouseDoubleClick (const juce::MouseEvent&)
{
    if (onDoubleClick) onDoubleClick();
    else setValue (defaultValue, true);
}

void PixSlider::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (wheelScrollsPage) { juce::Component::mouseWheelMove (e, w); return; }
    WheelSteps steps { wheelAccum, 10.0f };
    const int n = steps (w);
    wheelAccum = steps.accum;
    if (n == 0) return;
    if (onDragStart) onDragStart();
    setValue (value - n * (e.mods.isShiftDown() ? 0.002f : 0.01f), true);
}

// ---------------------------------------------------------------------------
bool paintModernFold (juce::Graphics& g, juce::Component& c, const juce::String& title)
{
    // a folded panel: the plate's title row alone, a key to open it
    const auto& t = modern::live();
    auto r = c.getLocalBounds().toFloat().reduced (0.0f);
    modern::polar::panel (g, r, t);
    const auto f = t.label (modern::polar::css (16));
    modern::paint::text (g, juce::String::fromUTF8 ("\xe2\x96\xb8  ") + t.caps (title.substring (0, 1) + title.substring (1).toLowerCase()),
                         r.reduced (t.s (9), 0), f, c.isMouseOver() ? t.text : t.muted, juce::Justification::centredLeft);
    return true;
}

void PixLabel::paint (juce::Graphics& g)
{
    // (UI-2) the status read-out: right-aligned, muted; long messages step down in size, then end in "..."
    const auto& t = modern::live();
    auto f = t.label (21);
    const float minH = f.getHeight() * 0.72f;
    while (f.getHeight() > minH && juce::GlyphArrangement::getStringWidth (f, text) > (float) getWidth()) f = f.withHeight (f.getHeight() * 0.95f);
    g.setColour (colour.isTransparent() ? t.muted : colour);
    if (modernLines > 1)
    {
        // (POLAR Design A R2) in the title row: a long message takes a second line before it is made smaller or cut
        f = (t.label (modern::polar::css (11)));
        g.setFont (f);
        g.drawFittedText (text, getLocalBounds(), juce::Justification::centredRight, modernLines, 0.85f);
        return;
    }
    g.setFont (f);
    g.drawText (text, getLocalBounds(), centre ? juce::Justification::centred : juce::Justification::centredRight, true);
    return;
}
} // namespace prv::ui

namespace prv::ui
{
// ---------------------------------------------------------------- the drag readout
void DragReadout::show (juce::Component& from, const juce::String& t)
{
    auto* r = instance;
    auto* parent = r != nullptr ? r->getParentComponent() : nullptr;
    if (parent == nullptr || ! parent->isParentOf (&from)) return;
    r->text = t.trim().toUpperCase();
    const float px = Theme::px;
    const int w = (int) std::ceil (PixelFont::textWidth (r->text, px) + px * 4);
    const int h = (int) std::ceil (px * (PixelFont::kCellH + 5));
    const auto area = parent->getLocalArea (&from, from.getLocalBounds());
    int x = area.getCentreX() - w / 2;
    int y = area.getY() - h - (int) px;
    if (y < 0) y = area.getBottom() + (int) px;                    // (no room above: below it)
    x = juce::jlimit (0, std::max (0, parent->getWidth() - w), x);
    y = juce::jlimit (0, std::max (0, parent->getHeight() - h), y);
    r->setBounds (x, y, w, h);
    r->setVisible (true);
    r->toFront (false);
    r->repaint();
}

void DragReadout::hide()
{
    if (instance != nullptr) instance->setVisible (false);
}

void DragReadout::paint (juce::Graphics& g)
{
    const auto& P = Theme::lightPalette();
    auto r = getLocalBounds().toFloat();
    g.setColour (P.ink);
    g.fillRect (r);                                               // (a hard edge, like a Workbench requester)
    r = r.reduced (std::max (1.0f, Theme::snap (Theme::px * 0.5f)));
    g.setColour (P.paper);
    g.fillRect (r);
    PixelFont::drawCentred (g, text, r, Theme::px, P.ink);
}

// ---------------------------------------------------------------------------
LeverSwitch::LeverSwitch (const juce::String& n, juce::StringArray o) : options (std::move (o)), name (n) {}

juce::Rectangle<float> LeverSwitch::polarKey (int k) const
{
    // its settings one under another, centred where a dial would be, its name where a dial's name is
    const auto& T = modern::live();
    const int n = std::max (1, options.size());
    const float names = T.s (modern::polar::css (14) * 1.18f) * 2.0f, gap = T.s (3), room = (float) getHeight() - names;
    const float kh = juce::jlimit (T.s (15), T.s (26), (room - gap * (float) (n - 1)) / (float) n), w = std::min ((float) getWidth() - T.s (6), T.s (104));
    const float y0 = std::max (0.0f, (room - kh * (float) n - gap * (float) (n - 1)) * 0.5f);
    return { ((float) getWidth() - w) * 0.5f, y0 + (kh + gap) * (float) k, w, kh };
}

int LeverSwitch::pickAt (float y) const
{
    for (int k = 0; k < options.size(); ++k) if (y < polarKey (k).getBottom() + 1.5f) return k;
    return std::max (0, options.size() - 1);
}

void LeverSwitch::paint (juce::Graphics& g)
{
    const float px = Theme::px;
    // (UI-4) on a modern synth page: a vertical segmented selector - one key per setting, the chosen one lit - in the
    // lever's own rows (pickAt is unchanged), the name under it
    const auto& T = modern::live();
    modern::State ps; ps.enabled = isEnabled();
    for (int k = 0; k < options.size(); ++k) { ps.hover = isMouseOver() && polarKey (k).contains (getMouseXYRelative().toFloat()); modern::polar::key (g, polarKey (k), T, options[k].toUpperCase(), k == selected, modern::KeyKind::Normal, ps, 0); }
    const float ny = polarKey (options.size() - 1).getBottom() + T.s (4);
    modern::paint::text (g, name.toUpperCase(), { 0.0f, ny, (float) getWidth(), T.s (20) }, T.label (modern::polar::css (14)), isEnabled() ? T.text : T.disabledText, juce::Justification::centred);
    return;
}

void LeverSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (onRightClick && e.mods.isPopupMenu()) { onRightClick(); return; }
    const int k = pickAt (e.position.y);
    if (k != selected && onPick) onPick (k);
}

void LeverSwitch::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    const int k = pickAt (e.position.y);
    if (k != selected && onPick) onPick (k);
}

} // namespace prv::ui
