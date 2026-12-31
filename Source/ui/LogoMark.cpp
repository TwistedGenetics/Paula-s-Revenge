// Paula's Revenge - (PW.10, item 25) the genome mark: see LogoMark.h
#include "LogoMark.h"
#include "../Prefs.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"

namespace prv::ui
{
static juce::PathStrokeType stroke (float u) { return { u * 1.8f, juce::PathStrokeType::mitered }; }

juce::Path LogoMark::outline (juce::Rectangle<float> title, float u)
{
    juce::Path bow; const float bx = title.getX() + u * 13, by = title.getCentreY(), bw = u * 19, bh = u * 6.5f;
    bow.startNewSubPath (bx, by - bh); bow.lineTo (bx + bw, by + bh); bow.lineTo (bx + bw, by - bh); bow.lineTo (bx, by + bh); bow.closeSubPath();
    return bow;
}
void LogoMark::drawStill (juce::Graphics& g, juce::Rectangle<float> title, float u) { g.setColour (modern::polar::col::of (0x4bcbf5)); g.strokePath (outline (title, u), stroke (u)); }

static juce::Font nameFont() { const auto& t = modern::live(); return t.label (modern::polar::css (21)).withExtraKerningFactor (0.09f); }
// TWISTED TRACKER as one shape, exactly where drawText puts it
juce::Path LogoMark::letters (juce::Rectangle<float> n)
{
    juce::GlyphArrangement ga; ga.addCurtailedLineOfText (nameFont(), "TWISTED TRACKER", 0.0f, 0.0f, n.getWidth(), false);
    ga.justifyGlyphs (0, ga.getNumGlyphs(), n.getX(), n.getY(), n.getWidth(), n.getHeight(), juce::Justification::centredLeft);
    juce::Path p; ga.createPath (p); return p;
}
static juce::Rectangle<float> nameArea (juce::Rectangle<float> title, float u, float right) { return title.withTrimmedLeft (u * 41).withRight (right - u * 6); }
void LogoMark::drawName (juce::Graphics& g, juce::Rectangle<float> title, float u, float right) { modern::paint::text (g, "TWISTED TRACKER", nameArea (title, u, right), nameFont(), modern::polar::col::of (0x4bcbf5), juce::Justification::centredLeft); }

bool LogoMark::wanted() { return prefs().getBoolValue ("animatedLogo", false); }
void LogoMark::setWanted (bool on) { prefs().setValue ("animatedLogo", on); prefs().saveIfNeeded(); }

void LogoMark::place (juce::Rectangle<float> title, float u, float right)
{
    area = title; px = u; nameRight = right; const auto n = nameArea (title, u, right);
    setBounds (outline (title, u).getBounds().expanded (u * 4).getUnion (n.withWidth (std::min (n.getWidth(), juce::GlyphArrangement::getStringWidth (nameFont(), "TWISTED TRACKER") + u * 8))).getSmallestIntegerContainer());
}
void LogoMark::tick (bool run, double now)
{
    if (! run) { lastMs = 0; return; }   // (held: the band waits where it is)
    if (lastMs > 0) phase = std::fmod (phase + juce::jlimit (0.0, 250.0, now - lastMs) / kCycleMs, 8.0);
    lastMs = now; repaint();
}
void LogoMark::paint (juce::Graphics& g)
{
    ++paints;
    g.addTransform (juce::AffineTransform::translation ((float) -getX(), (float) -getY()));
    const auto& t = modern::live(); const auto still = modern::polar::col::of (0x4bcbf5); const auto shape = outline (area, px); const auto b = shape.getBounds();
    // the band: a soft hump that enters at one end and leaves at the other, so nothing jumps where a passage ends. In the colours tracks wear (the scheme's)
    const double p = phase - std::floor (phase); const auto band = t.trackColour[(size_t) (1 + (int) std::floor (phase) * 2) % 8];
    if (p <= 0.0) { g.setColour (still); g.strokePath (shape, stroke (px)); drawName (g, area, px, nameRight); return; }   // (between two passages: the still mark's own drawing, whatever a platform makes of a gradient of one colour - NEW-104)
    // each strand its own colour, strong and light at its middle, with a soft glow under it that travels too
    const auto other = t.trackColour[(size_t) (4 + (int) std::floor (phase) * 2) % 8];
    auto hump = [p] (double at) { const double d = std::abs (at - (p * 1.9 - 0.45)) / 0.45; return d < 1.0 ? 0.5 + 0.5 * std::cos (d * juce::MathConstants<double>::pi) : 0.0; };
    auto strong = [] (juce::Colour c, double w) { return c.withMultipliedSaturation (1.6f).withMultipliedBrightness (1.15f).interpolatedWith (juce::Colours::white, (float) (0.55 * w * w * w)); };
    auto along = [&] (juce::Colour c, bool back, bool over)   // (over: the band alone, so the outline under it isn't drawn twice)
    {
        juce::ColourGradient gr (still, b.getX(), 0, still, b.getRight(), 0, false); gr.clearColours();
        for (int i = 0; i <= 16; ++i)
        {
            const double at = i / 16.0, w = std::min (1.0, 1.35 * hump (back ? 1.0 - at : at));
            gr.addColour (at, over ? strong (c, w).withMultipliedAlpha ((float) w) : still.interpolatedWith (strong (c, w), (float) w));
        }
        return gr;
    };
    {
        // (PW.13) the name: the same letters in the same place, the band going through them left to right with the first strand's
        const auto n = nameArea (area, px, nameRight); const auto f = nameFont(); const float w = std::max (1.0f, std::min (n.getWidth(), juce::GlyphArrangement::getStringWidth (f, "TWISTED TRACKER")));
        juce::ColourGradient gr (still, n.getX(), 0, still, n.getX() + w, 0, false); gr.clearColours();
        for (int i = 0; i <= 24; ++i) { const double at = i / 24.0, k = std::min (1.0, 1.35 * hump (at)); gr.addColour (at, still.interpolatedWith (strong (at < p * 1.9 - 0.45 ? other : band, k), (float) k)); }
        g.setGradientFill (gr); g.fillPath (letters (n));   // (PW.15, NEW-111: the letters as one shape. Drawn as text, macOS clips to each letter in turn, and the space between the words - no shape, so no clip - let the gradient fill the whole box)
    }
    juce::Path front; front.startNewSubPath (b.getX(), b.getBottom()); front.lineTo (b.getRight(), b.getY());
    for (const auto& [wide, alpha] : { std::pair<float, float> { 6.5f, 0.16f }, { 3.8f, 0.24f } })   // (the glow: nothing of it where the band isn't)
    {
        auto fade = [&, a = alpha] (juce::ColourGradient gr) { gr.multiplyOpacity (a); return gr; };
        g.setGradientFill (fade (along (band, false, true))); g.strokePath (shape, stroke (px * wide / 1.8f));
        g.setGradientFill (fade (along (other, true, true))); g.strokePath (front, stroke (px * wide / 1.8f));
    }
    g.setGradientFill (along (band, false, false)); g.strokePath (shape, stroke (px));
    // the second strand crosses in front, its band going the other way
    juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (b.reduced (px * 2, 0).getSmallestIntegerContainer());
    g.setGradientFill (along (other, true, true)); g.strokePath (front, stroke (px));
}
} // namespace prv::ui
