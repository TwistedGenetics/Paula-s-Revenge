// Paula's Revenge - black & white bevelled widgets drawn with the pixel font
#pragma once

#include <JuceHeader.h>
#include "PolarScheme.h"
#include "PixelFont.h"
#include <functional>

namespace prv::ui
{
struct Theme
{
    // the window's own colours (the chrome): set by the skin (WORKBENCH by default)
    static inline juce::Colour paper  { 0xffffffff };   // main background
    static inline juce::Colour panel  { 0xffe6e6e6 };   // panel fill
    static inline juce::Colour light  { 0xffffffff };   // bevel highlight
    static inline juce::Colour shadow { 0xff7a7a7a };   // bevel shadow
    static inline juce::Colour ink    { 0xff000000 };   // text and lines
    static inline juce::Colour stripe { 0xffefefef };   // every-4th-line band
    static inline juce::Colour band   { 0xffc4c4c4 };   // cursor line
    static inline juce::Colour pressed{ 0xffb0b0b0 };   // pressed/on buttons
    static inline juce::Colour faint  { 0xff8c8c8c };   // dimmed text (still dark on light)

    // size of one font pixel for the UI, set by the editor on resize; and how many screen
    // pixels make one of ours (2 on a Retina screen) - text and lines snap to them
    static float px;
    static inline float deviceScale = 1.0f;
    static float snap (float v) { return std::round (v * deviceScale) / deviceScale; }

    // SKINS: WORKBENCH (light), DARK, KICKSTART 1.3 (blue, white, orange), HIGH CONTRAST,
    // GLASS (deep blue, glossy), MODERN (light and flat), STUDIO (flat greys and orange, smooth type),
    // NEON (navy, rounded, glowing cyan), HARDWARE (matte black, LED buttons, amber pattern), PRISM (slate, colour, note bars),
    // BLUEWAVE (a wavetable synth's charcoal and blue), PAPER (light and clean), VIOLET (dark purple, glowing lilac),
    // EMBER (warm charcoal and orange), FOREST (deep green and lime), PRISM II (PRISM without the bars: coloured notes and effects),
    // AURORA (near black washed purple to navy, smoky rounded panes, pill buttons, pastel mint / yellow / coral),
    // BOOMBOX, DARK II, GLASS II, DARK III, MUTATOR (v1.01: MUTATOR X's matte black, navy screens, colour A green to
    // colour B cyan, Montserrat) and POLAR (v1.01: gunmetal plates, embossed keys, sunken wells, a cyan glow, Barlow caps)
    enum class SkinId { Workbench = 0, Dark, Kickstart, HighContrast, Glass, Modern, Studio, Neon, Hardware, Prism,
                        BlueWave, Paper, Violet, Ember, Forest, Prism2, Aurora, Boombox, DarkII, GlassII, DarkIII,
                        Mutator, Polar,
                        MutatorHeritage, PolarHeritage,   // (Beta 2: MUTATOR's / POLAR's window with each synth's own hardware panel)
                        Count };   // (append only: the number is saved)
    static constexpr int kSkins = (int) SkinId::Count;
    // (Owner, 27 Dec 2026: POLAR only) the app has one look, POLAR. The others can't be chosen, and a saved one opens in POLAR. Their code stays until the
    // clean-up after PW.8 (docs/design/legacy-instruments/). Only the tests turn this on, to go on checking that code
    static inline bool retiredSkins = false;
    static int allowedSkin (int id) { return retiredSkins ? juce::jlimit (0, kSkins - 1, id) : (int) SkinId::Polar; }
    static juce::String skinName (SkinId);
    // (Beta 2) a skin is two choices: the HOST (the window, panels, pattern, mixer, editors) and the INSTRUMENT PRESENTATION
    // (how a built-in synth's page is drawn). MUTATOR HERITAGE = MUTATOR's host + HERITAGE instruments; POLAR HERITAGE likewise.
    enum class Presentation { Vintage = 0, Modern, Heritage };   // VINTAGE: the retro skins' synth panels, as they always were
    static SkinId hostOf (SkinId id) { return id == SkinId::MutatorHeritage ? SkinId::Mutator : id == SkinId::PolarHeritage ? SkinId::Polar : id; }
    static Presentation presentationOf (SkinId id)
    {
        return (id == SkinId::MutatorHeritage || id == SkinId::PolarHeritage) ? Presentation::Heritage
             : (id == SkinId::Mutator || id == SkinId::Polar) ? Presentation::Modern : Presentation::Vintage;
    }
    static bool skinIsDark (int id) { return id != (int) SkinId::Workbench && id != (int) SkinId::Modern && id != (int) SkinId::Paper; }
    // how raised and sunken things are drawn: Amiga bevels, glass (a gloss on top, a soft inner shadow), or flat (thin borders)
    enum class Style { Bevel, Glass, Flat };
    // Colours for the pattern area and spectrum strip (and the accents everywhere):
    // SELECTED, MODULATED (orange), RECORDING (red), one colour per track.
    struct Skin
    {
        SkinId id = SkinId::Workbench;
        Style style = Style::Bevel;
        bool dark = false;
        bool smoothType = false;   // real typefaces instead of the pixel font (STUDIO, NEON, HARDWARE, PRISM)
        int sans = 0;              // the labels' typeface (PixelFont::Sans)
        float round = 0.6f;        // corner radius, in font pixels
        bool gradient = false;     // faces lit from above (NEON)
        bool glow = false;         // on = glowing (NEON)
        bool leds = false;         // on = an LED lit along the top, the face stays (HARDWARE)
        bool noteBars = false;     // the pattern: notes as bars in their track's colour, held until the next (PRISM)
        bool colourNotes = false;  // the pattern: notes in their track's colour, effects a lighter shade of it (PRISM II)
        bool gloss = false;   // (GLASS II: a glassy shine over buttons and panes)
        bool wash = false;         // the window behind everything: a soft wash from washA (top left) to washB (AURORA)
        juce::Colour washA, washB;
        juce::Colour bg, text, dim, stripe, band, cursor, cursorEdge, rule, hot, specBar;
        juce::Colour accentSel, accentMod, accentRec;
        juce::Colour track[16];   // (9-16 the same as 1-8)
        // (v1.01) MUTATOR and POLAR: their own materials (every other skin leaves these off)
        int knobStyle = 0;         // 0 today's, 1 MUTATOR's lit encoder, 2 POLAR's dome
        bool ledTitles = false;    // MUTATOR: plates titled with a lit LED, a lit line along the top
        bool emboss = false;       // POLAR: plates and keys lit from above with hard edges, sunken wells
        bool angledRail = false;   // POLAR: the bottom view bar's keys are angled tabs
        bool edgeGlow = false;     // POLAR: a glowing cyan line down the pattern's left edge
        juce::Colour amber, slot, bezel, accentB, disabledInk, well, wellTop;
        bool custom() const { return knobStyle != 0; }   // (MUTATOR or POLAR host: also the two HERITAGE skins)
        SkinId host = SkinId::Workbench;                  // (Beta 2) the host this skin's window is drawn as
        Presentation presentation = Presentation::Vintage;
        bool heritage() const { return presentation == Presentation::Heritage; }
    };
    static Skin skin;
    static void setSkin (bool dark);         // WORKBENCH or DARK
    static void setSkinId (SkinId);
    static inline bool crt = false;          // CRT: scanlines over the window

    static void bevel (juce::Graphics& g, juce::Rectangle<float> r, bool raised, float t);
    // the window's background: the paper colour, or (a skin with a wash) the wash - drawn once per size and kept
    static void paintBackground (juce::Graphics&, juce::Rectangle<int> area);
    static void panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title);

    // The page colours. The chrome palette is the window's; a page marked dark (the instrument,
    // MIDI-out and mixer / effect pages) uses the page palette (dark in the dark skin; the
    // same as the chrome in the others). Widgets look theirs up from the page they're on.
    struct Palette { juce::Colour paper, panel, light, shadow, ink, pressed, faint, hover, edge, pressedInk; };
    static const Palette& lightPalette();    // the chrome
    static const Palette& darkPalette();     // a marked page's
    static const Palette& palFor (const juce::Component& c);
    static void markDarkPage (juce::Component& c) { c.getProperties().set ("prvDarkPage", true); }
    static void bevel (juce::Graphics& g, juce::Rectangle<float> r, bool raised, float t, const Palette&);
    static void panelBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const Palette&);
    // (v1.01) OUTLINED sections: on the skins with a dark window (DARK II, HARDWARE, NEON, VIOLET, EMBER...) every
    // section gets a clear rim, a touch lighter inside, so they stand apart; the bars at the top and bottom get a rule
    static bool outlined();
    // (v1.01) MUTATOR / POLAR: a soft glow round a rounded rectangle (rings fading out: cheap, no blur), a plate,
    // a sunken screen / well, and a key face
    static void softGlow (juce::Graphics&, juce::Rectangle<float> r, float radius, juce::Colour, float size, float alpha);
    static void customPlate (juce::Graphics&, juce::Rectangle<float> r, const juce::String& title);
    static void customWell (juce::Graphics&, juce::Rectangle<float> r, float radius);
    static void customKey (juce::Graphics&, juce::Rectangle<float> r, bool on, bool down, bool over, juce::Colour accent, bool angled = false);
    static void outlineBox (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const Palette&);

    // (v1.01) VINTAGE PANELS: a built-in synth's page drawn as a piece of 80s / 90s gear - its own colours (whatever the
    // skin), wood cheeks or rack ears, an LCD for the title, knobs for its controls. Our own designs, no maker's.
    enum class PanelLook { None = 0, Cream, Walnut, Membrane, Sampler, Rack, DrumWood, DrumCream, DrumBlack, Count };
    struct PanelSkin
    {
        Palette pal;                       // what the controls on it draw with
        juce::Colour face, face2;          // the panel itself, top to bottom
        int sides = 0;                     // 0 none, 1 wood (or black) cheeks, 2 rack ears with screws
        juce::Colour side, side2;          // the cheeks' / ears' colours
        bool brushed = false;              // fine lines across the face (brushed metal)
        juce::Colour lcdBg, lcdInk;        // the title's display
        juce::Colour knob, knobHi, knobPtr, knobArc;
        juce::Colour stripe[5];            // each section's colour band
        // (v1.01 II) the hardware look: how sections are drawn, the knobs' printed scale, the display's colours
        int titleStyle = 0;                // 0 a coloured bar across the top (and a strip at the foot), 1 a printed outline with the name set into it
        juce::Colour scale;                // the numbers and ticks round a knob, the scale beside a fader
        juce::Colour barInk;               // the words on a section's bar
        int display = 0;                   // the display: 0 green scope, 1 amber scope, 2 green LCD, 3 blue-green VFD
    };
    static const PanelSkin* panelSkin (PanelLook);
    static const PanelSkin* panelSkinFor (const juce::Component&);
    static void markPanelLook (juce::Component& c, PanelLook l)
    {
        if (l == PanelLook::None) c.getProperties().remove ("prvPanel");
        else c.getProperties().set ("prvPanel", (int) l);
    }
};

// (mixer stage 6) a short mark on a key's top-right corner (an insert's A / M), readable and high-contrast
void paintKeyBadge (juce::Graphics&, juce::Rectangle<float> key, const juce::String& text, juce::Colour accent);

class PixButton : public juce::Button
{
public:
    explicit PixButton (const juce::String& buttonText, bool toggle = false);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    void paintBadge (juce::Graphics&, juce::Rectangle<float>) const;   // (mixer stage 6: "prvBadge")
    float textScale = 1.0f;
    // lit with a colour when on: a stripe along its foot (Theme::skin.accentRec for recording,
    // accentMod for learning / modulating, accentSel for the page you're on); transparent = none
    juce::Colour onAccent { juce::Colours::transparentBlack };
    std::function<void()> onRightClick;   // set: a right-click opens this instead of clicking the button
    // PICTURES: a small pixel icon left of the label - only when it fits beside the label at full size
    // (never instead of it, never shrinking it); and anything drawn behind the label (an EQ's curve...)
    enum class Icon { None, Folder, Disk, Page, Help, Undo, Redo, Mixer, Spectrum, Curve, Radio, Arrange, Knob, Search };
    Icon icon = Icon::None;
    std::function<void (juce::Graphics&, juce::Rectangle<float>, const Theme::Palette&)> decorate;
    bool iconShown = false;               // (the last paint had room for it: tests)
    static void drawIcon (juce::Graphics&, Icon, float x, float y, float px, juce::Colour);
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (onRightClick && e.mods.isPopupMenu()) { rightDown = true; onRightClick(); return; }
        rightDown = false;
        juce::Button::mouseDown (e);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (rightDown) { rightDown = false; return; } juce::Button::mouseUp (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! rightDown) juce::Button::mouseDrag (e); }
    // (Production Workflow item 11) set: a double-click does this too (after the click it starts with)
    std::function<void()> onDoubleClick;
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (onDoubleClick && ! e.mods.isPopupMenu()) onDoubleClick(); else juce::Button::mouseDoubleClick (e); }
private:
    bool rightDown = false;
};

// Value box: "LABEL  [-] 123 [+]" with drag-to-change on the number
class NumberBox : public juce::Component
{
public:
    NumberBox (const juce::String& label, int minV, int maxV, int value);

    void setValue (int v, bool notify = false);
    int  getValue() const { return value; }
    void setRange (int minV, int maxV) { lo = minV; hi = maxV; setValue (value); }

    std::function<void (int)> onChange;
    std::function<juce::String (int)> format = [] (int v) { return juce::String (v); };
    std::function<void()> onRightClick;   // (MOD-V4 B) set: a right-click opens this (and doesn't move it)
    int labelChars = 6;     // width reserved for the label
    int valueChars = 3;
    bool compact = false;   // the transport row: no spare room around the label and the number (text full size)

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool allowTyping = true;   // double-click the number to type one in
    // (PW.4 C05) a box whose number isn't its value as typed (OUT in tenths of a dB): how typed text becomes the value, the hint the typing
    // window shows, and how many steps a wheel notch moves
    std::function<int (const juce::String&)> parse;
    juce::String typeHint;
    int wheelStep = 1;
    float modernLabelW = -1;   // (UI-2) the modern layout's label width (-1: measured)
    bool steppersShown() const { return minus.isVisible() && plus.isVisible(); }   // (tests)
    bool noSteppers = false;   // (POLAR Design A R2) no - / + keys: the number is dragged, wheeled or typed (double-click)

    int preferredWidth (float px) const;
    const juce::String& getLabel() const { return label; }

private:
    float labelWidth (float px) const;
    juce::String label;
    int lo, hi, value;
    int dragStart = 0;
    float wheelAccum = 0;
    PixButton minus { "-" }, plus { "+" };
    juce::Rectangle<float> valueArea;
};

// Horizontal slider: bevelled trough with a black fill bar
class PixSlider : public juce::Component
{
public:
    explicit PixSlider (const juce::String& label);
    // (v1.01 II) on a hardware panel: the cap's own colour (else the panel's), and a fader in place of the knob
    juce::Colour capFace, capHi, pointer;
    bool fader = false;
    static int faderHeight (float px, int labelLines, float dial = 28.0f) { return (int) (px * (dial * 1.6f + 9.5f * (float) labelLines)); }
    bool wheelScrollsPage = false;         // (PW.12: on a page that scrolls) the wheel over it scrolls the page, and never turns it
    int steps = 0;                         // a whole-number control: this many places (its dial snaps)
    bool showValue = true;                 // (the drum machines' columns: just the name; the value as it's turned)
    static int knobHeightNoValue (float px, float dial) { return (int) (px * (dial + 2 + 9.5f)); }
    float value = 0.5f;
    std::function<void (float)> onChange;
    std::function<juce::String (float)> format = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };
    bool rangeLook = false;                // (PW.7, POLAR) a volume along a thin line with a round handle, its name before it and its value after
    int labelChars = 5;
    float valueChars = 4.5f;

    void setValue (float v, bool notify = false);
    void setLabel (const juce::String& l) { if (l != label) { label = l; repaint(); } }
    const juce::String& getLabel() const { return label; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    float defaultValue = 0.5f;
    // (v1.01) a knob: the dial, its value under it and the name under that (up to two lines); drag up / down
    bool knob = false;
    float dialPx = 19.0f;   // the dial's size, in font pixels
    // (Test Build 4, PG-022 / WP5, the approved rotary style; POLAR) its name over a charcoal knob with a magenta arc, the value
    // and unit under it; dragged up / down as a knob (set knob too); bipolar: the arc from the top. modDepth: a modulator's
    // reach on it, a thin outer arc (0: none)
    bool rotary = false, bipolar = false;
    float modDepth = 0.0f;
    // (Mac feedback MF-006 R2, POLAR's PARAMS modules - the approved concept's knob) the dial on top with its name and value under
    // it, the value arc in the module's colour (arcColour) with a soft glow, a lit pointer on a metal face. The same control (drag,
    // wheel, double-click, modulation arcs); off: the approved FX-page knob (name over a magenta arc, value in a well)
    bool nameBelow = false;
    juce::Colour arcColour { 0xff2fd3ff };
    float nameTextH = 0;   // (nameBelow) its name's and value's size, design units (0: from the dial) - a module's knobs share one
    static float moduleTextH (float dialPx);   // (nameBelow) the name's and value's text size, design units, for a dial of that many pixels
    static int knobHeight (float px, int labelLines, float dial = 19.0f) { return (int) (px * (dial + 2 + 9 + 9.5f * (float) labelLines)); }
    static juce::StringArray knobLines (const juce::String& label, float width, float px);
    std::function<void()> onDoubleClick;   // replaces the reset-to-default when set
    std::function<void()> onDragStart;     // e.g. to mark an undo step
    std::function<void()> onRightClick;    // set: a right-click opens this instead of moving it
    // (MOD-V4 B) the ring: on a POLAR knob, a press on the ring round the dial (not its centre) drags how far the modulation source picked in
    // the dock moves it - total: the drag so far (up / right +, 200 points the whole range), first: its first move. Returns what to show
    // while dragging; empty: not handled (no dock source here) - the press turns the knob as usual
    std::function<juce::String (float total, bool first)> onRingDrag;
    bool inRing (juce::Point<float> local) const;   // (a rotary knob) the press is on the ring, not the dial's centre
    // MODULATION: the range it's moved in and where it is now (-1 = not modulated; (Mac feedback MF-004, POLAR) modNow below 0 with a
    // range: modulated, but no live value to show - the effect isn't playing)
    float modLo = -1, modHi = -1, modNow = -1;
    // (PW.6, the approved ring) thick, in its source's colour; what moves it and how far, written under the dial ("LFO 1 +42%"); auto: an
    // automation lane plays it (A). modBack: the ring falls below the set value from a negative depth (drawn hollow at its far end)
    juce::Colour modColour { 0x00000000 };
    juce::String modTag;
    bool automated = false, modNegative = false;
    void setModSource (juce::Colour c, const juce::String& tag, bool isAuto, bool negative)
    {
        if (c != modColour || tag != modTag || isAuto != automated || negative != modNegative) { modColour = c; modTag = tag; automated = isAuto; modNegative = negative; repaint(); }
    }
    void paintModTag (juce::Graphics&, juce::Rectangle<float> under);
    void setMod (float lo, float hi, float now)
    {
        if (std::abs (lo - modLo) > 0.002f || std::abs (hi - modHi) > 0.002f || std::abs (now - modNow) > 0.002f) { modLo = lo; modHi = hi; modNow = now; repaint(); }
    }

    // (PW.7) POLAR's approved knob in whatever room it has: the dial, then its value, its name (two lines when it must) and what moves it
    struct PolarDial { juce::Rectangle<float> dial, value, name, tag; float textH = 16.8f, tagH = 14.4f; juce::StringArray lines; float squeeze = 1.0f; };
    PolarDial polarDial() const;
    float dialLimit = 0.0f;   // (0: the design's own size; else the largest this page wants, reference pixels)

private:
    void paintPolarDial (juce::Graphics&);
    juce::String label;
    float dragStartValue = 0;
    float wheelAccum = 0;
    bool rightDown = false;
    bool ringDragging = false, ringFirst = false;   // (MOD-V4 B)
    juce::Rectangle<float> trough() const;
    void setFromX (float x);
};

// (v1.01 II) a lever switch, as on a hardware panel: a bat in a slot, its settings beside it (the one chosen lit);
// click one, or drag the lever
class LeverSwitch : public juce::Component
{
public:
    LeverSwitch (const juce::String& name, juce::StringArray options);
    int selected = 0;
    std::function<void (int)> onPick;
    std::function<void()> onRightClick;
    void setSelected (int k) { if (k != selected) { selected = k; repaint(); } }
    const juce::String& getName2() const { return name; }
    int preferredWidth (float px) const;
    int preferredHeight (float px) const;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    juce::StringArray options;
private:
    juce::String name;
    int pickAt (float y) const;
    float lineH() const;
    juce::Rectangle<float> polarKey (int k) const;   // (PW.7) a setting's key in POLAR, in whatever room the control has
};

// SMARTER LAYOUT: a folded sidebar panel - just its title bar (click it to open the panel)
bool paintModernFold (juce::Graphics&, juce::Component&, const juce::String& title);   // (UI-2) false: not modern
class FoldBar : public juce::Component
{
public:
    explicit FoldBar (const juce::String& t) : title (t) { setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
    juce::String title;
    std::function<void()> onClick, onRightClick;
    void paint (juce::Graphics& g) override
    {
        if (paintModernFold (g, *this, title)) return;   // (UI-2: MUTATOR / POLAR)
        const auto& P = Theme::palFor (*this);
        Theme::panelBox (g, getLocalBounds().toFloat(), juce::String::charToString ((juce::juce_wchar) 4) + " " + title, P);
        if (isMouseOver()) { g.setColour (P.ink.withAlpha (0.08f)); g.fillRect (getLocalBounds()); }
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); }
        else if (onClick) onClick();
    }
};

// LIVE FEEDBACK: the value, big, beside whatever is being dragged (sliders, faders, mini bars).
// The editor owns the one bubble; controls call show() while dragging and hide() on release.
class DragReadout : public juce::Component
{
public:
    DragReadout() { setInterceptsMouseClicks (false, false); setAlwaysOnTop (true); }
    static inline DragReadout* instance = nullptr;
    static void show (juce::Component& from, const juce::String& text);
    static void hide();
    static juce::String current() { return instance != nullptr && instance->isVisible() ? instance->text : juce::String(); }
    void paint (juce::Graphics&) override;
private:
    juce::String text;
};

// Turns mouse-wheel / trackpad scrolling into whole steps at a calm rate:
// one step per wheel notch, and a gentle trackpad swipe moves a few steps.
// (the value controls - NumberBox, PixSlider - use this; scrolling views use ScrollSteps below)
struct WheelSteps
{
    float accum = 0;
    float stepsPerUnit = 10.0f;   // trackpad: steps per unit of scroll
    int operator() (const juce::MouseWheelDetails& w)
    {
        const float d = std::abs (w.deltaY) >= std::abs (w.deltaX) ? w.deltaY : w.deltaX;
        if (! w.isSmooth)
        {
            // a mouse wheel: one step per notch, whatever the acceleration
            accum = 0;
            return d > 0 ? -1 : (d < 0 ? 1 : 0);
        }
        accum += -d * stepsPerUnit;
        const int steps = (int) accum;
        accum -= (float) steps;
        return steps;
    }
};

// (PG-017, Beta 3.1) Scrolling a view (the ARRANGER, the BLOCK's lines, the SEQUENCE and other lists) in whole steps,
// controlled on every device:
// - a mouse wheel: one step per notch. macOS's wheel acceleration is ignored. Windows and Linux count a notch by its size,
//   so the small events of precision touchpads and high-resolution wheels add up to a notch (each used to be a whole one).
// - a trackpad or Magic Mouse: steps in proportion to the distance the fingers move.
// - the momentum after the fingers lift (inertial events) moves nothing: the view stops when the fingers stop.
// - a gesture keeps the axis it started on, so a slightly diagonal swipe does not wander onto the other axis.
// - no single event moves more than maxPerEvent steps.
struct ScrollSteps
{
    float accum = 0;
    float stepsPerUnit = 10.0f;   // trackpad: steps per unit of scroll (JUCE: a unit is 512 points of a Mac trackpad)
    int maxPerEvent = 3;
    int operator() (const juce::MouseWheelDetails& w) { return step (w, juce::Time::getMillisecondCounter()); }
    int step (const juce::MouseWheelDetails& w, juce::uint32 nowMs)   // (tests give the time)
    {
        if (w.isInertial) return 0;
        const float ax = std::abs (w.deltaX), ay = std::abs (w.deltaY);
        if (ax == 0.0f && ay == 0.0f) return 0;
        if (nowMs - lastMs > 200 || axis == 0) { axis = ay >= ax ? 1 : 2; accum = 0; }   // (a new gesture: a pause of 0.2 s)
        lastMs = nowMs;
        const float d = axis == 1 ? w.deltaY : w.deltaX;
        if (d == 0.0f) return 0;   // (only the other axis moved)
        float units;
        if (! w.isSmooth)
        {
           #if JUCE_MAC
            units = 1.0f;                               // a notch, however fast the wheel turned
           #elif JUCE_WINDOWS
            units = std::abs (d) / (60.0f / 256.0f);    // a notch (WHEEL_DELTA, 120) reaches JUCE as 0.5 * 120 / 256
           #else
            units = std::abs (d) / (50.0f / 256.0f);    // X11: a notch is 50 / 256
           #endif
        }
        else units = std::abs (d) * stepsPerUnit;
        const float dir = d > 0 ? -1.0f : 1.0f;
        if (accum * dir < 0) accum = 0;   // (turned back: start again from here)
        accum += dir * units;
        const int steps = juce::jlimit (-maxPerEvent, maxPerEvent, (int) (accum + dir * 0.001f));   // (0.999 of a notch is a notch)
        accum = (std::abs ((float) steps) >= (float) maxPerEvent) ? 0.0f : accum - (float) steps;
        return steps;
    }
private:
    juce::uint32 lastMs = 0;
    int axis = 0;   // the gesture's axis: 1 vertical, 2 horizontal
};

// Scrolls at a steady rate while a drag is held past an edge (timer driven).
class EdgeScroller : private juce::Timer
{
public:
    std::function<void (int dir)> onStep;   // move one step (-1 up/left, +1 down/right), then redo the drag
    // overshoot: how far (in pixels) the pointer is past the edge; negative = before the start
    void update (float overshoot, float unit)
    {
        dir = overshoot < 0 ? -1 : (overshoot > 0 ? 1 : 0);
        if (dir == 0) { stopTimer(); return; }
        // about 12 steps a second, up to ~30 further out
        const float far = juce::jlimit (0.0f, 1.0f, std::abs (overshoot) / std::max (1.0f, unit * 6.0f));
        const int ms = juce::roundToInt (80.0f - 47.0f * far);
        if (! isTimerRunning()) { startTimer (ms); }
        else if (std::abs (getTimerInterval() - ms) > 8) startTimer (ms);
    }
    void stop() { dir = 0; stopTimer(); }
private:
    int dir = 0;
    void timerCallback() override { if (dir != 0 && onStep) onStep (dir); }
};

// Static pixel-font text
class PixLabel : public juce::Component
{
public:
    PixLabel (const juce::String& t = {}, bool centred = false) : text (t), centre (centred) { setInterceptsMouseClicks (false, false); }
    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }
    const juce::String& getText() const { return text; }
    void paint (juce::Graphics& g) override;
    float textScale = 1.0f;
    juce::Colour colour { juce::Colours::transparentBlack };   // (none: the page's text colour)
    int modernLines = 1;       // (POLAR Design A R2) the status read-out in the title row: up to this many lines
private:
    juce::String text;
    bool centre;
};
// CRT: scanlines along the font's pixel rows and darker corners, over everything; it never takes a
// click (shown when Theme::crt is on)
class CrtOverlay : public juce::Component
{
public:
    CrtOverlay() { setInterceptsMouseClicks (false, false); setAlwaysOnTop (false); }
    void paint (juce::Graphics& g) override
    {
        const float px = Theme::px;
        const auto clip = g.getClipBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.16f));
        const float line = std::max (1.0f / Theme::deviceScale, Theme::snap (px * 0.34f));
        for (float y = std::floor (clip.getY() / px) * px; y < clip.getBottom(); y += px)
            g.fillRect (clip.getX(), Theme::snap (y + px - line), clip.getWidth(), line);
        // the tube's corners
        const auto b = getLocalBounds().toFloat();
        juce::ColourGradient vg (juce::Colours::transparentBlack, b.getCentre(), juce::Colours::black.withAlpha (0.28f),
                                 b.getTopLeft(), true);
        vg.addColour (0.75, juce::Colours::transparentBlack);
        g.setGradientFill (vg);
        g.fillRect (clip);
    }
};
} // namespace prv::ui
