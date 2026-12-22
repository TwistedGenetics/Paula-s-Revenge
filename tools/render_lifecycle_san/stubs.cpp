// Paula's Revenge - the harness links only juce_core and juce_events, but the app's JuceHeader.h (needed for the engine types) brings
// juce_graphics' colour constants, which are built at start-up with this constructor - the same as juce_graphics' own
#include <JuceHeader.h>
juce::Colour::Colour (const juce::uint32 col) noexcept
    : argb (static_cast<juce::uint8> ((col >> 24) & 0xff), static_cast<juce::uint8> ((col >> 16) & 0xff),
            static_cast<juce::uint8> ((col >> 8) & 0xff), static_cast<juce::uint8> (col & 0xff)) {}
