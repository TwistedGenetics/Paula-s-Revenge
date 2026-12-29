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

bool LogoMark::wanted() { return prefs().getBoolValue ("animatedLogo", false); }
void LogoMark::setWanted (bool on) { prefs().setValue ("animatedLogo", on); prefs().saveIfNeeded(); }

void LogoMark::place (juce::Rectangle<float> title, float u)
{
    area = title; px = u;
    setBounds (outline (title, u).getBounds().expanded (u * 4).getSmallestIntegerContainer());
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
    if (p <= 0.0) { g.setColour (still); g.strokePath (shape, stroke (px)); return; }   // (between two passages: the still mark's own drawing, whatever a platform makes of a gradient of one colour - NEW-104)
    auto along = [&] (bool back, bool over)   // (over: the band alone, so the outline under it isn't drawn twice)
    {
        juce::ColourGradient gr (still, b.getX(), 0, still, b.getRight(), 0, false); gr.clearColours();
        for (int i = 0; i <= 12; ++i)
        {
            const double at = i / 12.0, d = std::abs ((back ? 1.0 - at : at) - (p * 1.7 - 0.35)) / 0.35, w = d < 1.0 ? 0.5 + 0.5 * std::cos (d * juce::MathConstants<double>::pi) : 0.0;
            gr.addColour (at, over ? band.withMultipliedAlpha ((float) w) : still.interpolatedWith (band, (float) w));
        }
        return gr;
    };
    g.setGradientFill (along (false, false)); g.strokePath (shape, stroke (px));
    // the second strand crosses in front, its band going the other way
    juce::Path front; front.startNewSubPath (b.getX(), b.getBottom()); front.lineTo (b.getRight(), b.getY());
    juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (b.reduced (px * 2, 0).getSmallestIntegerContainer());
    g.setGradientFill (along (true, true)); g.strokePath (front, stroke (px));
}
} // namespace prv::ui
