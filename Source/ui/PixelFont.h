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

    static float textWidth (const juce::String& text, float px) { return polar ? polarWidth (text, px) : (float) forScreen (text).length() * kCellW * px; }
    // (PW.7) under POLAR every word is the approved typeface at the approved sizes: `px` (3 at 1440 x 940) is its usual 13 px text, and a width is
    // the words' own
    static inline bool polar = false;
    static float polarWidth (const juce::String& text, float px);
    static float polarHeight (float px);      // the font's height for a pixel size

    // On a PC the Cmd key is Ctrl: the word CMD is shown as CTRL (on by default on Windows;
    // tests can switch it on elsewhere)
    static bool& ctrlKeyNames();
    static juce::String forScreen (const juce::String& text);
    static float textHeight (float px) { return kCellH * px; }
    // screen pixels per unit (2 on Retina): text starts on a whole screen pixel, so it stays crisp
    static inline float snapScale = 1.0f;

    // SMOOTH TYPE (the STUDIO skin): the same cells, drawn with real typefaces - numbers and
    // anything placed by position in a monospaced face, labels (centred / left in an area) in a sans.
    // Every layout stays as it is: a character never takes more room than its pixel cell.
    static inline bool smooth = false;
    enum Sans { Inter = 0, SpaceGrotesk, BarlowCondensed, Nunito, Montserrat };   // (Montserrat: v1.01, the MUTATOR skin)
    static inline int sans = Inter;   // the labels' typeface

    // Adds the text's pixels to a rectangle list (fast for big blocks of text)
    static void addText (juce::RectangleList<float>& list, const juce::String& text, float x, float y, float px);
    // a block of text in one colour, filled at once: the pixels, or (smooth type) the glyph outlines
    struct TextList
    {
        juce::RectangleList<float> rects;
        juce::GlyphArrangement glyphs;   // (smooth type)
        juce::Path path;                 // (smooth type: the symbols only the pixel font has)
        bool isEmpty() const { return rects.isEmpty() && glyphs.getNumGlyphs() == 0 && path.isEmpty(); }
        void clear() { rects.clear(); glyphs.clear(); path.clear(); }
        void fill (juce::Graphics& g) const
        {
            if (! rects.isEmpty()) g.fillRectList (rects);
            if (glyphs.getNumGlyphs() > 0) glyphs.draw (g);
            if (! path.isEmpty()) g.fillPath (path);
        }
    };
    static void addText (TextList& list, const juce::String& text, float x, float y, float px);

    static void draw (juce::Graphics& g, const juce::String& text, float x, float y, float px, juce::Colour c);
    static void drawCentred (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float px, juce::Colour c);
    static void drawLeft (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float px, juce::Colour c);

    // (v1.01) the vintage panels: their words in smooth type (BARLOW CONDENSED), whatever the skin - for as long as this lives
    struct PanelType
    {
        bool s; int k; bool p;
        PanelType() : s (smooth), k (sans), p (polar) { smooth = true; sans = BarlowCondensed; polar = false; }
        ~PanelType() { smooth = s; sans = k; polar = p; }
    };
    // how wide words really are as they're drawn now: their pixel cells, or (smooth type) the typeface's own width,
    // never more than the cells (the panels measure their names with it, in BARLOW CONDENSED)
    static float labelWidth (const juce::String& text, float px);
    // a real font for panel artwork (names on the panel, the numbers round a knob): one of Sans, any height
    static juce::Font face (int which, float height);

    // Largest whole-ish pixel size that fits `chars` characters into `width`
    static float fitPx (int chars, float width, float maxPx);
};
} // namespace prv::ui
