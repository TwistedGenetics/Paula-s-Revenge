// Paula's Revenge - (PW.7) POLAR as the owner approved it on 25 December 2026 (docs/design/approved-polar-v3-2026-12-25): the one place its
// controls are drawn. ModernTheme's painters come here when the skin is POLAR; MUTATOR and the other skins never do. Every size below is the
// reference's own CSS pixel, multiplied by the window's scale (1 at 1440 x 940 and above).
#pragma once
#include "ModernTheme.h"

namespace prv::ui::modern::polar
{
// colours the reference names (its other colours are in Tokens::make)
namespace col
{
    inline juce::Colour of (juce::uint32 rgb) { return pc (0xff000000 | rgb); }
    inline juce::Colour heading = juce::Colour (0xffa7e4f9), panelEdge = juce::Colour (0xff3c6879), rowOn = juce::Colour (0xff163b4d), rowOnEdge = juce::Colour (0xff39c6eb), reused = juce::Colour (0xffe5c480), focus = juce::Colour (0xff31d3f7), input = juce::Colour (0xff121922), inputEdge = juce::Colour (0xff445364), moduleEdge = juce::Colour (0xff39707e), dockEdge = juce::Colour (0xff6b608a), dockHead = juce::Colour (0xffd2c9ef), value = juce::Colour (0xff56cffa), note = juce::Colour (0xffc3e8f5), inst = juce::Colour (0xff77b9db), vol = juce::Colour (0xffadd1b7), fx = juce::Colour (0xffc7b084), hex = juce::Colour (0xfff2c14e), record = juce::Colour (0xffff5971), soft = juce::Colour (0xff98a6b4), rowActive = juce::Colour (0xff174052), rowActiveEdge = juce::Colour (0xff34c2ed), rowBeat = juce::Colour (0xff1d2833), graph = juce::Colour (0xff101721), graphEdge = juce::Colour (0xff3f4857);
    inline void remake()   // (PW.9: in the colours the scheme has now)
    { heading = of (0xa7e4f9); panelEdge = of (0x3c6879); rowOn = of (0x163b4d); rowOnEdge = of (0x39c6eb); reused = of (0xe5c480); focus = of (0x31d3f7); input = of (0x121922); inputEdge = of (0x445364); moduleEdge = of (0x39707e); dockEdge = of (0x6b608a); dockHead = of (0xd2c9ef); value = of (0x56cffa); note = of (0xc3e8f5); inst = of (0x77b9db); vol = of (0xadd1b7); fx = of (0xc7b084); hex = of (0xf2c14e); record = of (0xff5971); soft = of (0x98a6b4); rowActive = of (0x174052); rowActiveEdge = of (0x34c2ed); rowBeat = of (0x1d2833); graph = of (0x101721); graphEdge = of (0x3f4857); }
}
inline float css (float px) { return px * 1.2f; }   // the browser's font size (its em) as JUCE's font height (Barlow's ascent + descent)

float keyTextFor (juce::Rectangle<float>, const Tokens&);     // the reference's step for a key of that height: 13, 12, 11 or 10 px (as a font height, unscaled)
void key (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String& text, bool on, KeyKind, State, float textHeight);
void panel (juce::Graphics&, juce::Rectangle<float>, const Tokens&);                          // SEQUENCE, BLOCK, INSTRUMENTS, the pattern: a heading at the left, a rule under it
void module (juce::Graphics&, juce::Rectangle<float>, const Tokens&);                         // a device's section
void moduleHeading (juce::Graphics&, juce::Rectangle<float> row, const Tokens&, const juce::String&);   // centred, a fading rule each side
void field (juce::Graphics&, juce::Rectangle<float>, const Tokens&, bool focus = false);      // a value, a list to pick from, a search box
void choice (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String&, State);
void knob (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float value, bool bipolar, int steps, State);
// the modulation band round a knob: from / to 0..1 on the knob's own travel, live < 0: none
void ring (juce::Graphics&, juce::Rectangle<float> knob, const Tokens&, float from, float to, float live, juce::Colour);
inline float& dialMax() { static float v = 84.0f; return v; }   // the largest dial, reference pixels: 84, 100 in a window 1800 wide or more, 66 / 76 with the dock at FOCUS
float dialArea (float dial);                                  // the room a dial of that size takes with its modulation band
float ringRadius (float knobDiameter, const Tokens&);         // its middle, from the knob's centre (what a drag has to reach)
void fader (juce::Graphics&, juce::Rectangle<float> channel, juce::Rectangle<float> cap, const Tokens&, State);
void meter (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float level, float peak);
void inputMeter (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float level, float hold, float threshold);   // a level along a line, blue to amber (hold, threshold: 0..1, below 0 none)
void listRow (juce::Graphics&, juce::Rectangle<float>, const Tokens&, bool on, bool odd = false);
void graph (juce::Graphics&, juce::Rectangle<float>, const Tokens&, int columns = 8, int rows = 4);
void trace (juce::Graphics&, const juce::Path&, const Tokens&, juce::Colour);                 // a curve on it
void graphName (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String&);  // its name, small, top left
void adsr (juce::Graphics&, juce::Rectangle<float>, const Tokens&, float attack, float decay, float sustain, float release, juce::Colour, const juce::String& name);
// a page's heading line: what it is, in the accent, and a few quieter words after it
void pageTitle (juce::Graphics&, juce::Rectangle<float>, const Tokens&, const juce::String& title, const juce::String& after = {});
inline float wordsW (const Tokens& t, const juce::String& s, float px) { return juce::GlyphArrangement::getStringWidth (t.label (css (px)), s); }
inline int keyW (const Tokens& t, const juce::String& s, float px = 13.0f) { return juce::roundToInt (wordsW (t, s.toUpperCase(), px) + t.s (21)); }   // a key as wide as its words
}
