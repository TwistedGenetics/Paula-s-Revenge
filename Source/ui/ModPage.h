// Paula's Revenge - the MODULATION page (in the mixer): 32 modulators down the left, 16 at a time (D8: 1-16 / 17-32); the selected
// one's source, its controls (and a STEPPER's 16 steps), what it's doing now, and up to 8 targets,
// each with its own AMOUNT.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"

namespace prv::ui
{
class MiniBar;
class MixerPage;

class ModPage : public juce::Component
{
public:
    ModPage (PaulaProcessor&, MixerPage&);
    ~ModPage() override;

    std::function<void (const juce::String&)> onStatus;

    int  selected() const { return sel; }
    void select (int mod);
    void refresh();                          // controls follow the song
    void tick();                             // what the modulators are doing now
    void setSource (ModSource);              // for the selected one (an undo step)
    void setBypass (bool);                   // (WP8) the selected one moves nothing while bypassed (its routes kept; an undo step)
    void setFxSmooth (bool);                 // (WP7 / D3) the song's SMOOTH FX MOVES (an undo step)
    PixButton& smoothKey() { return smoothBtn; }   // (tests)
    void addRoute (ModRoute);                // to the selected one (an undo step); false when it has 8
    void removeRoute (int k);
    void setStep (int step, float v, bool merge);
    void showSourceMenu();
    void showTargetMenu();
    juce::String modButtonText (int m) const;   // (tests)
    juce::String bankButtonText (int b) const;  // (tests) "1-16: 3 ON"
    int  shownBank() const { return sel / kModsShown; }   // (tests)
    bool modButtonShown (int m) const { return modBtn[m]->isVisible(); }   // (tests)
    juce::String capacityText() const;          // (tests) "ALL 32 IN USE: CLEAR ONE" when full, else empty
    static constexpr int kModsShown = 16;       // (D8) the list shows 16 at a time
    bool polar() const;                         // (owner, 13 Dec 2026) POLAR: the FX device's knobs, no sliders
    bool amountIsKnob (int k) const;            // (tests) route k's AMOUNT shown as a knob
    bool paramIsKnob (int i) const;             // (tests) control i shown as the FX device's knob
    static constexpr int kModBanks = (kMods + kModsShown - 1) / kModsShown;
    juce::String routeText (int k) const;       // (tests)
    juce::Rectangle<int> stepsBounds() const { return stepsArea.toNearestInt(); }   // (tests)

    // a target's name: "TRACK 1 TAPE ECHO: FEEDBACK", "TRACK 2: VOLUME"
    static juce::String targetName (PaulaProcessor&, int target, int param);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    PaulaProcessor& proc;
    MixerPage& mixer;
    int sel = 0;
    std::unique_ptr<PixButton> modBtn[kMods];
    std::unique_ptr<PixButton> bankBtn[kModBanks];   // (D8) 1-16 / 17-32
    PixButton sourceBtn { "SOURCE: OFF" }, clearBtn { "CLEAR" }, addBtn { "ADD TARGET..." };
    PixButton bypassBtn { "BYPASS", true };   // (Test Build 6, WP8: the same BYPASS as the device panel's)
    PixButton smoothBtn { "SMOOTH FX MOVES", true };   // (WP7 / D3: the song's switch, under the list)
    // (MOD-V4 B) OVERVIEW: the banks at a glance beside the list (the list: the SONG MODULATORS)
    PixButton overviewBtn { "OVERVIEW: THE BANKS", true };
  public:
    PixButton mixerModBtn { "MIXER MODULATION" };   // (M-5: the mixer's bank, its own page - spec s8)
    PixButton allSettingsBtn { "ALL SETTINGS..." };  // (M-5: the selected one's TB6 settings, on the effect it moves)
  private:
    std::unique_ptr<class ModOverview> overview;
public:
    void showOverview (bool);
    bool overviewShown() const;
    ModOverview* overviewView() const { return overview.get(); }   // (tests)
private:
    PixButton macroA { "AUTO A (V)" }, macroB { "AUTO B (J)" };
    NumberBox macroTrack { "TRACK", 1, 16, 1 };
    std::unique_ptr<PixSlider> param[kModParams];
    std::unique_ptr<PixButton> paramToggle[kModParams];
    struct Row;
    std::unique_ptr<Row> rows[kModRoutes];
    juce::Rectangle<float> listMeters[kMods], meterArea, stepsArea, routesHead, macroInfo, infoArea, capacityArea;
    juce::Rectangle<int> paramsFrame, routesFrame;   // (POLAR, owner 13 Dec 2026: the modules' borders)
    void layoutPolar (juce::Rectangle<int> r, int n);
    float shown[kMods] {};
    int dragStep = -1;
    Modulator& cur();
    void edit (const juce::String& label, bool merge, std::function<void (Modulator&)> fn);
    void setMacroKnob (int knob);
    void stepAt (juce::Point<float>, bool merge);
};
} // namespace prv::ui
