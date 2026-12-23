// Paula's Revenge - (Modulation V4, MOD-V4 B) the song's modulation at a glance, on the MODULATION page beside its list (the list is the SONG
// MODULATORS section: the 32-modulator pool - FOLLOWER, STEPPER, RANDOM, MSEG, MACRO, KEY, VELOCITY and the older LFO / ENV, M-8): every
// bank that moves something - the mixer's, then each instrument's - with its sources and what each moves (and by how much). OPEN takes you
// to that bank's dock (the instrument's EDIT or FX page, or the mixer). Read only: the edits are made where the controls are.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"

namespace prv::ui
{
class ModOverview : public juce::Component
{
public:
    explicit ModOverview (PaulaProcessor&);
    void refresh();                          // follows the song
    struct Line { int bank = -1; bool header = false; juce::String text; };
    const std::vector<Line>& lines() const { return shown; }   // (tests)
    PixButton* openKey (int bank) const;     // (tests)
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    PaulaProcessor& proc;
    std::vector<Line> shown;
    std::vector<std::pair<int, std::unique_ptr<PixButton>>> openBtns;
    juce::String emptyText;
};
} // namespace prv::ui
