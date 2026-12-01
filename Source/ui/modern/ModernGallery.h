// Paula's Revenge - the modern component gallery (GUI stage UI-1): the real components, as the app draws them,
// laid out like the component sheet (docs/gui/reference/paulas-revenge-skin-components.png) for direct comparison,
// and a second page with every state, size and the remaining components. A development screen: not part of the app's
// pages; rendered by tools/gui_audit.
#pragma once

#include "ModernControls.h"
#include <memory>
#include <vector>

namespace prv::ui::modern
{
class GallerySheet : public juce::Component   // 1440 x 940: MUTATOR left, POLAR right, as the component sheet
{
public:
    GallerySheet();
    ~GallerySheet() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Half;
    std::vector<std::unique_ptr<Half>> halves;
};

class GalleryStates : public juce::Component  // 1440 x 1500: every state, size and the remaining components
{
public:
    GalleryStates();
    ~GalleryStates() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    struct Half;
    std::vector<std::unique_ptr<Half>> halves;
};
} // namespace prv::ui::modern
