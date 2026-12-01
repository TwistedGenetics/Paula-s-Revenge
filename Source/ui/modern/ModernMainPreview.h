// Paula's Revenge - the modern main-window layout policy and its rendered proposal (GUI stage UI-1)
//
// ModernLayout places the concept's regions (docs/gui/reference/paulas-revenge-*-skin.png) for any window size: a
// branded title area, a file row, a transport row, the SEQUENCE / BLOCK / INSTRUMENTS plates, the pattern with its
// spectrum, the output row with L / R meters, the SEP / VOL row and the view row. The geometry is the concept's at
// 1440 x 940 and scales with the window (never below 0.9, so the type stays at least as large as the concept's);
// keys that don't fit a row move into its MORE overflow in their stated order of importance, and the pattern widens to
// more tracks instead of growing its type. MainPreview renders that layout with the real modern components and demo
// data (UI-2 wires the editor's own controls into the same layout; until then nothing here is connected to the app).
#pragma once
#include "ModernControls.h"
#include <memory>
#include <vector>

namespace prv::ui::modern
{
// one row of keys: each with its width at scale 1 and its priority (lower goes into the overflow first)
struct RowItem { juce::String text; float width; int priority; bool on = false; KeyKind kind = KeyKind::Normal; };
struct RowFit { std::vector<int> shown; std::vector<int> overflow; };
// which keys fit `available` pixels (at `scale`, with `gap`), keeping order; the rest go to the overflow
RowFit fitRow (const std::vector<RowItem>&, float available, float scale, float gap, float overflowWidth);

class MainPreview : public juce::Component
{
public:
    explicit MainPreview (Look);
    ~MainPreview() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    float layoutScale() const { return scale; }
    int visibleTracks() const { return tracksShown; }
private:
    Look look;
    Tokens t;
    float scale = 1.0f;
    int tracksShown = 4;
    bool showInsWave = true;
    std::vector<std::unique_ptr<juce::Component>> kids;
    struct Regions;
    std::unique_ptr<Regions> reg;
    template <typename C> C& make();
    void clearKids();
    void paintPattern (juce::Graphics&);
    void layoutRow (const std::vector<RowItem>&, juce::Rectangle<float> area, float gap, bool tabs = false);
};
} // namespace prv::ui::modern
