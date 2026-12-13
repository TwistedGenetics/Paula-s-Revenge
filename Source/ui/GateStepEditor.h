// Paula's Revenge - (Test Build 6, WP8 / D7) the TREMOLO GATE's step editor on POLAR's FX device: its 8 / 16 / 32 steps
// (the pattern the slot keeps in two hidden parameters - never knobs, never targets), clicked or dragged open and shut, the
// step playing lit (from the mixer, repainted only when it moves). Right-click: COPY, PASTE, RESET (the default chop),
// ALL OPEN, ALL SHUT, INVERT, SHIFT. Every change is an undo step (a drag is one).
#pragma once

#include <JuceHeader.h>
#include "../engine/MixerTypes.h"
#include <functional>

namespace prv::ui
{
class GateStepEditor : public juce::Component
{
public:
    GateStepEditor();
    void show (const FxSlot&);               // the slot's GATE as it is now
    void tick (int step, bool playing);      // the step the mixer is on (-1 none)
    int  steps() const { return count; }
    uint32_t pattern() const { return bits; }
    int  stepAt (juce::Point<float> local) const;

    // edits (public for tests): each an undo step through onEdit (merge: the rest of a drag)
    void setStepOpen (int step, bool open, bool merge);
    void setPattern (uint32_t, const juce::String& label);
    void copy();
    bool paste();                            // false with nothing copied
    static uint32_t& clipboard() { static uint32_t c = 0; return c; }
    static bool& clipboardFull() { static bool f = false; return f; }

    std::function<void (const juce::String& label, bool merge, std::function<void (FxSlot&)> fn)> onEdit;
    std::function<void (const juce::String&)> onStatus;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    uint32_t bits = kGateDefaultPattern;
    int count = 16, mode = 0, live = -1;
    bool livePlaying = false, dragOpen = true, dragMerged = false;
    int lastDragStep = -1;
    juce::Rectangle<float> cells() const;
    void showMenu();
};
} // namespace prv::ui
