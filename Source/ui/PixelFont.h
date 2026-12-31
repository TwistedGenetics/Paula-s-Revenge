// Paula's Revenge - original 5x7 pixel font, drawn as crisp rectangles at any size
#pragma once

#include <JuceHeader.h>

namespace prv::ui
{
class PixelFont
{
public:
    // Each glyph sits in a 6x8 cell (5x7 glyph + 1 px spacing). `px` is the
    // size of one font pixel in screen units.
    static constexpr int kCellW = 6;
    static constexpr int kCellH = 8;

    static float textWidth (const juce::String& text, float px) { return polarWidth (text, px); }
    // (PW.7) every word is the approved typeface at the approved sizes: `px` (3 at 1440 x 940) is its usual 13 px text, and a width is the words' own
    static float polarWidth (const juce::String& text, float px);
    static float polarHeight (float px);      // the font's height for a pixel size

    // On a PC the Cmd key is Ctrl: the word CMD is shown as CTRL (on by default on Windows;
    // tests can switch it on elsewhere)
    static bool& ctrlKeyNames();
    static juce::String forScreen (const juce::String& text);
    static float textHeight (float px) { return kCellH * px; }
    // screen pixels per unit (2 on Retina): text starts on a whole screen pixel, so it stays crisp
    static inline float snapScale = 1.0f;

    // a block of text in one colour, filled at once: numbers and anything placed by position, in a monospaced face, a character to a cell
    struct TextList
    {
        juce::GlyphArrangement glyphs;
        juce::Path path;                 // (the symbols only the pixel font has)
        bool isEmpty() const { return glyphs.getNumGlyphs() == 0 && path.isEmpty(); }
        void clear() { glyphs.clear(); path.clear(); }
        void fill (juce::Graphics& g) const
        {
            if (glyphs.getNumGlyphs() > 0) glyphs.draw (g);
            if (! path.isEmpty()) g.fillPath (path);
        }
    };
    static void addText (TextList& list, const juce::String& text, float x, float y, float px);

    static void draw (juce::Graphics& g, const juce::String& text, float x, float y, float px, juce::Colour c);
    static void drawCentred (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float px, juce::Colour c);
    static void drawLeft (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float px, juce::Colour c);

    // how wide a label is, with the space after it
    static float labelWidth (const juce::String& text, float px);
    static float keyWidth (const juce::String& text, float px);     // as set in a key at that size, never more than 6 a character (HELIX's TABLE keys)
    static juce::Font face (float height);   // the labels' typeface as a font

    // Largest whole-ish pixel size that fits `chars` characters into `width`
    static float fitPx (int chars, float width, float maxPx);
};
} // namespace prv::ui
