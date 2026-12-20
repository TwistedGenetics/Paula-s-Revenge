// Paula's Revenge - (Test Build 6, WP8) a built-in effect's device modulation panel on POLAR's FX device: tabs for the sources
// the effect supports (LFO 1 / LFO 2 / ENV 1 / ENV 2 / FOLLOWER / STEP - ENV only where notes reach the effect), each a view
// of a song modulator routed to the slot (engine/DeviceMods.h), so the MODULATION page and this panel edit the same settings.
// A tab shows the modulator's graph (ui/ModGraph: drawn from the engine), its controls as the effect's own 12-unit knobs and
// keys, and a bipolar AMOUNT knob for each control of this effect it moves (right-click: invert, remove). The header: the
// tabs, BYPASS, REMOVE (only this effect's routes - a modulator still moving something else is kept), the modulator's
// number (to the MODULATION page) and the fold key. Every edit is an undo step. No second framework, nothing hidden.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "../engine/DeviceMods.h"
#include "Widgets.h"
#include "ModGraph.h"
#include "GateStepEditor.h"

namespace prv::ui
{
class MixerPage;

class DeviceModPanel : public juce::Component
{
public:
    DeviceModPanel (PaulaProcessor&, MixerPage&);
    ~DeviceModPanel() override;

    void setSlot (int slot);                 // the effect page's slot (a built-in effect)
    int  slot() const { return fxSlot; }
    void refresh();                          // follows the song (tabs, the modulator, its controls)
    void tick();                             // the engine's live values: the graph's step / output (repaints only on a change)
    bool collapsed() const { return folded; }
    void setCollapsed (bool);
    int  preferredHeight() const;            // the header alone when folded, else the header and the body
    int  preferredWidth() const;             // (PG-028) the narrowest it can be with every header key whole (tabs, BYPASS, MOD, fold)
    static int bodyUnits();                  // the body's height in UI units (Theme::px)

    DeviceTab tab() const { return curTab; }
    void selectTab (DeviceTab);
    const std::vector<DeviceTab>& tabs() const { return shownTabs; }
    int  modulator() const;                  // the current tab's modulator (-1: none yet)

    // the panel's actions (public for tests; each one an undo step, said in the status line)
    bool addModulator (int param, float amount = 0.5f);   // on the current tab: a free modulator moving this control
    void removeModulator();                  // the current tab's: off this effect (kept if it moves anything else)
    bool addTarget (int param);              // the current tab's modulator also moves this control
    void setRouteAmount (int route, float amount, bool merge);   // route number (0 .. 7) of the tab's modulator, -1 .. 1
    void invertRoute (int route);
    void removeRoute (int route);
    void setBypass (bool);
    void setParam (int i, float v, bool merge);           // the modulator's control i
    void setExt (const juce::String& label, std::function<void (ModExt&)> fn, bool merge = false);
    void setTrigger (int mode);              // LFO / STEPPER / MSEG: 0 FREE, 1 RETRIG, 2 ONE-SHOT (LFO / STEPPER)
    void setEnvType (bool mseg);             // ENV 1 / 2: the ADSR or the MSEG
    void showAddMenu();                      // ADD ... : the controls it can move
    juce::String statusText() const { return lastStatus; }   // (tests)
    juce::String capacityText() const;       // "ALL 32 MODULATORS ARE IN USE ..." when none is free, else empty

    std::function<void (const juce::String&)> onStatus;
    std::function<void (int mod)> onOpenModPage;

    ModGraph& graph() { return *graphView; }
    // (WP8 / D7) a TREMOLO with its GATE on: a GATE STEPS tab first, its step editor across the section's body
    GateStepEditor& gateEditor() { return *gate; }
    bool gateTabShown() const { return gateShown; }
    bool onGateTab() const { return onGate && gateShown; }
    void selectGateTab();
    // (tests) the knobs and keys shown for the tab, by their names
    juce::StringArray knobNames() const;
    juce::StringArray keyNames() const;
    PixSlider* knobNamed (const juce::String&) const;
    PixButton* keyNamed (const juce::String&) const;
    PixButton& foldKey() { return foldBtn; }

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    PaulaProcessor& proc;
    MixerPage& mixer;
    int fxSlot = -1;
    bool folded = false;
    DeviceTab curTab = DeviceTab::Lfo1;
    std::vector<DeviceTab> shownTabs;
    std::unique_ptr<PixButton> tabBtn[(int) DeviceTab::Count];
    PixButton bypassBtn { "BYPASS", true }, removeBtn { "REMOVE" }, modBtn { "MOD -" }, foldBtn { "-" }, addBtn { "ADD" }, pageBtn { "MODULATION PAGE" };
    std::unique_ptr<ModGraph> graphView;
    std::unique_ptr<GateStepEditor> gate;
    PixButton gateTabBtn { "GATE STEPS", true };
    bool gateShown = false, onGate = false, gateWasShown = false;
    juce::Rectangle<float> gateInfo;
    // the controls: knobs and keys, laid out as the effect's own grid (12 units); what each one does is set by refresh()
    struct Knob { std::unique_ptr<PixSlider> s; std::function<void (float, bool)> set; int route = -1; };
    struct Key  { std::unique_ptr<PixButton> b; std::function<void()> click; };
    static constexpr int kKnobs = 12, kKeys = 8;
    Knob knobs[kKnobs];
    Key keys[kKeys];
    int nKnobs = 0, nKeys = 0;
    juce::Rectangle<float> infoArea, emptyArea;
    juce::String lastStatus, emptyText;
    void say (const juce::String&);
    void edit (const juce::String& label, bool merge, std::function<void (ModSettings&)> fn);
    void editMod (const juce::String& label, bool merge, std::function<void (Modulator&)> fn);
    void configureControls (const Modulator&, int m);
    void addKnob (const juce::String& name, float value, std::function<juce::String (float)> fmt, std::function<void (float, bool)> set, bool bipolar = false, float def = 0.5f, int route = -1);
    void addKey (const juce::String& name, bool on, std::function<void()> click);
    juce::String paramName (int param) const;
    int  notesTrack() const;                 // the track whose notes a new modulator here follows (-1 any)
    void showRouteMenu (int route);
};
} // namespace prv::ui
