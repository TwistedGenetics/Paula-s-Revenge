// Paula's Revenge - (PW.10, item 25) the Twisted Genetics genome mark: drawn once into the window's background, or - Animated Logo on - by this small
// component in its place, with a slow band of colour along its two strands and, since PW.13, through TWISTED TRACKER beside it. The same outline and letters in both; off, nothing here is shown, painted or timed
#pragma once
#include <JuceHeader.h>

namespace prv::ui
{
struct LogoMark : juce::Component
{
    LogoMark() { setInterceptsMouseClicks (false, false); setVisible (false); }
    static juce::Path outline (juce::Rectangle<float> title, float unit);   // (unit: a POLAR unit in pixels)
    static void drawStill (juce::Graphics&, juce::Rectangle<float> title, float unit);
    static bool wanted();                     // the setting (off until it is turned on)
    static void setWanted (bool);
    static constexpr double kCycleMs = 4000.0;   // one passage of the band (PW.12, the owner's failed test 18: 8 s of a pale tint on a mark 20 pixels wide couldn't be seen)
    static void drawName (juce::Graphics&, juce::Rectangle<float> title, float unit, float right);   // TWISTED TRACKER beside the mark, still; right: where the header's next box begins
    static juce::Path letters (juce::Rectangle<float> area);
    void place (juce::Rectangle<float> title, float unit, float right);   // (as the header is laid out)
    void tick (bool run, double nowMs);       // 15 times a second; run: nothing holds it
    void paint (juce::Graphics&) override;
    double phase = 0;                         // passages so far (each in the next track colour)
    int paints = 0;                           // (tests)
private:
    juce::Rectangle<float> area; float px = 1.0f, nameRight = 0; double lastMs = 0;
};
} // namespace prv::ui
