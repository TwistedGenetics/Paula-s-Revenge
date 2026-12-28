// Paula's Revenge - the modern design system for the MUTATOR and POLAR skins (GUI stage UI-1)
//
// One set of design tokens per skin (colours, type, spacing, radii, materials, state colours) and one set of painters
// that draw every component from those tokens alone. The 21 retro skins never reach this code: it is used only when
// Theme's skin is MUTATOR or POLAR. Nothing here runs on the audio thread, allocates per frame beyond JUCE's own
// path drawing, or touches the engine. Acceptance references: docs/gui/reference/*.png.
#pragma once

#include <JuceHeader.h>
#include "../PolarScheme.h"

namespace prv::ui::modern
{
enum class Look { Mutator = 0, Polar };

// the interaction state every control is drawn in
struct State
{
    bool enabled = true, hover = false, focus = false, pressed = false;
};

// what a key means when it is on (its colour family)
// (Test Build 4, Feature Update 5 / PG-022b) Outline: a secondary action drawn as a thin cyan outline (DETACH / ATTACH) - never a
// selected face, even when "on"
enum class KeyKind { Normal = 0, Secondary, Record, Outline };

struct Tokens
{
    Look look = Look::Mutator;
    bool polar() const { return look == Look::Polar; }

    // --- palette (docs/gui/reference/paulas-revenge-skin-components.png; hex values win over rendered pixels)
    juce::Colour window, windowLift;                 // the window, and its lift near the top centre (POLAR)
    juce::Colour plate, plateTop, plateFoot, plateRim, edge;
    juce::Colour keyTop, keyMid, keyFoot, keyEdge;   // a key at rest
    juce::Colour text, muted, dim, disabledText, fieldLabel;
    juce::Colour screen, screenTop, well, wellEdge, dropdown, grid, track, bezel;
    juce::Colour accent, accentDeep;                 // MUTATOR colour A / POLAR cyan
    juce::Colour second;                             // MUTATOR colour B / POLAR lit blue
    juce::Colour mod;                                // modulation: MUTATOR colour B, POLAR violet
    juce::Colour hot, amber, rim, ice;
    juce::Colour onTop, onFoot, onRim;               // ON faces
    juce::Colour onBTop, onBFoot, onBRim;            // ON - B (secondary)
    juce::Colour recTop, recFoot, recRim;            // REC
    juce::Colour sliderFrom, sliderTo;               // slider / meter fill
    juce::Colour specFrom, specTo;                   // spectrum bars, foot to top
    juce::Colour trackColour[16];                    // (9-16 as 1-8, but in a colour scheme)

    // --- geometry, in logical pixels at scale 1 (1440 x 940); multiply by scale
    float scale = 1.0f;
    float plateRadius = 7, keyRadius = 6, wellRadius = 5;
    float unit = 4;                                   // the spacing unit: gaps are 2, 3, 4 or 6 units

    // --- type
    float letterSpacing = 0;                          // extra kerning factor (POLAR caps: about 1 px)
    juce::Font label (float h) const;                 // keys, titles: Montserrat Bold / Barlow Condensed SemiBold
    juce::Font labelLight (float h) const;            // knob names, subtitles: Montserrat Medium / Barlow Condensed
    juce::Font mono (float h) const;                  // numbers, the pattern: JetBrains Mono Bold
    bool uppercaseLabels = false;                     // POLAR sets every label in capitals
    juce::String caps (const juce::String& s) const { return uppercaseLabels ? s.toUpperCase() : s; }

    int si (float v) const { return (int) std::round (s (v)); }   // (whole pixels)
    float s (float v) const { return v * scale; }
    static const Tokens& get (Look);
    static Tokens make (Look, float scale);
};

// ------------------------------------------------------------------ the app's live state (UI-2)
// the tokens the app's own widgets draw with while MUTATOR or POLAR is the skin: the editor's modern layout sets the
// look and the scale on every resize
Tokens& live();
void setLive (Look, float scale);
void remakeLive();   // (PW.9: the live tokens again, in the colours the scheme has now)
// a widget draws the modern way when the skin is MUTATOR or POLAR and it, or a component it sits in, carries the
// "prvModern" property (the editor marks the main window's controls, panels and pattern; pages not yet redesigned keep
// their current drawing until UI-3..UI-5)
bool appliesTo (const juce::Component&);
// the pixel font's control characters (1 play, 2 stop, 3 up, 4 down, 5 record dot) as real symbols
juce::String symbols (const juce::String&);

// ------------------------------------------------------------------ painters (all geometry from the tokens)
namespace paint
{
    // a soft glow round a path: stroked layers fading out (cheap, no image blur)
    void glowStroke (juce::Graphics&, const juce::Path&, juce::Colour, float width, float spread, float strength);
    void glowFill (juce::Graphics&, const juce::Path&, juce::Colour, float spread, float strength);

    void window (juce::Graphics&, juce::Rectangle<float>, const Tokens&);
    // a plate with its title: MUTATOR a lit LED and the name left; POLAR the name centred between fading hairlines.
    // Returns the area inside, below the title.
    juce::Rectangle<float> plate (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String& title = {});
    void sectionTitle (juce::Graphics&, juce::Rectangle<float> row, const Tokens&, const juce::String& title);
    // a recessed well / screen (lists, value boxes, displays)
    void well (juce::Graphics&, juce::Rectangle<float>, const Tokens&, bool screen = false, bool focus = false);
    void key (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String& text, bool on, KeyKind, State,
              float textHeight = 0, bool angled = false);
    // a rotary knob. value 0..1; bipolar: the arc grows from 12 o'clock; modFrom / modTo: a modulation range (0..1,
    // modTo < 0: none) and modLive the live modulated value (< 0: none); steps > 1: a stepped knob (tick marks)
    void knob (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float value, bool bipolar, float modFrom,
               float modTo, float modLive, int steps, State);
    void hslider (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float value, State, float modFrom = -1, float modTo = -1);
    // a mixer fader: recessed channel, dB scale (marks at the given dB values), unity line, cap. fit (Mac feedback MF-002): the
    // cap, channel and scale drawn smaller together (the cap keeps its proportions) - 1: as always
    void fader (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float value01, float unity01, State, bool showScale = true,
                float fit = 1.0f);
    // (MF-002) the fit a fader needs beside a meter whose plate starts at plateLeft: 1 (r unchanged) when, at full size, its cap
    // clears the scale's marks and the plate (the 1-8 / 9-16 strips); else r is ended 3 units before the plate and the largest fit
    // that clears both is returned
    float faderFit (juce::Rectangle<float>& r, const Tokens&, float plateLeft, bool showScale = true);
    // (MF-002; tests) where the cap's edges and the scale's end are for a fader drawn in r at that fit
    void faderGeometry (juce::Rectangle<float> r, const Tokens&, bool showScale, float fit, float& scaleRight, float& capLeft, float& capRight);
    void led (juce::Graphics&, juce::Point<float> centre, float diameter, const Tokens&, bool on, juce::Colour colour = {}, float glow = 1.0f);
    // a segmented meter (vertical when taller than wide): level and peak 0..1, the colour of its lit segments
    void meter (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float level, float peak, juce::Colour colour,
                int segments = 0);
    void tab (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String& text, bool on, State);
    // a value box: [-] [ value ] [+] with the label to its left (label may be empty)
    void numberBox (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String& label, const juce::String& value,
                    State, float labelWidth = 0);
    void dropdown (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String& text, State);
    // spectrum bars from real magnitudes (0..1 each) with peak caps
    void spectrum (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const float* bars, const float* peaks, int n);
    void waveform (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const float* samples, int n, juce::Colour = {});
    // the title area's logo: a double helix, TWISTED GENETICS and the PAULA'S REVENGE wordmark
    void wordmark (juce::Graphics&, juce::Rectangle<float>, const Tokens&);
    void helix (juce::Graphics&, juce::Rectangle<float>, const Tokens&);
    void text (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Font, juce::Colour, juce::Justification,
               float kerning = 0);
    // (Beta 2) words on a page, never cut: the label (or mono) face at up to maxHeight, smaller until they fit the area
    void textFit (juce::Graphics&, const juce::String&, juce::Rectangle<float>, const Tokens&, bool mono, juce::Colour,
                  juce::Justification, float maxHeight);
}
} // namespace prv::ui::modern
