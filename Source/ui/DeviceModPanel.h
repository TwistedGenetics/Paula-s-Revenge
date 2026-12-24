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
#include "ChoiceBox.h"   // (MenuItem)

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
    static int bodyUnits();                  // the body's height in UI units (Theme::px) at the reference 12-unit dial: the least it asks for
    // (Production Workflow D1, item 1) the section adapts to the room the page gives it: its knobs between these sizes, the graph
    // taking the rest - beside the knobs (as before) or, with the height for it, over them (concept A)
    static constexpr float kModDialMin = 10.0f, kModDialMax = 16.0f, kGraphMinW = 48.0f, kGraphMinH = 22.0f, kGraphTopMinH = 36.0f, kGraphMaxH = 72.0f,
                           kGraphRowW = 40.0f;   // (the one-row section's graph: at least this wide)
    int  heightFor (int width) const;        // the height it uses at this width: its controls with all the room they want
    int  rowHeight() const;                  // the least for one row of its smallest knobs (the short section's MORE... row)
    void setDialCap (float units) { dialCap = juce::jlimit (kModDialMin, kModDialMax, units); }   // its knobs never larger than the effect's
    float dialNow() const { return dialUnits; }   // (tests) the knobs' dial now, in UI units
    bool graphAbove() const { return graphOnTop; }
    bool roomless() const { return noRoom; }
    bool compactRow() const { return compact; }   // (tests) a short section: one row - the graph, the knobs that fit, EXPAND (item 1)
    // (item 1, owner option B, PW CP2 review) whether everything the tab shows is on the screen whole; if not, a click on a tab, ADD or
    // EXPAND asks the page (onExpand) to give the section the whole FX workspace
    bool fullyShown() const { return ! folded && ! shownTabs.empty() && ! compact && ! noRoom && ! cramped; }
    void expandIfCramped() { if (! fullyShown() && onExpand) onExpand(); }
    std::function<void()> onExpand;
    PixButton& moreKey() { return moreBtn; }  // (tests) no room even for the smallest knobs: they're hidden, a line says where they are
    int  minimumHeight() const;              // the least that shows the controls: two rows of the smallest knobs (D1)

    DeviceTab tab() const { return curTab; }
    void selectTab (DeviceTab);
    // (item 33, CP15 review s9) MORE: the modulators moving this effect that no tab shows (a third LFO, a RANDOM, one made on the
    // MODULATION page) - picked from its menu, one is shown and edited in this section as a tab's would be. The same modulators: nothing
    // duplicated; the MODULATION page keeps every one
    std::vector<int> otherModulators() const;
    void showOther (int mod);                // (in the section; -1: back to the tabs)
    int  shownOther() const { return pinned; }
    std::vector<MenuItem> moreMenuItems();   // (tests)
    std::vector<MenuItem> notesMenuItems();  // (item 32) WHOSE NOTES TRIGGER IT? - AUTO on an instrument's insert (tests too)
    PixButton& moreTabKey() { return otherBtn; }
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
    PixButton otherBtn { "MORE", true };     // (item 33: the overflow tab)
    int pinned = -1;                         // (the modulator MORE shows: -1 none)
    std::unique_ptr<ModGraph> graphView;
    std::unique_ptr<GateStepEditor> gate;
    PixButton gateTabBtn { "GATE STEPS", true };
    bool gateShown = false, onGate = false, gateWasShown = false;
    bool v4GateOnly = false;   // (M-5) the V4 default: only the effect's own GATE steps here, none of the song-modulator tabs
    bool v4Open = false;       // (M-5) opened on demand from SONG MODULATORS (ALL ITS SETTINGS): the whole section, as in the earlier layout
  public:
    void setOpenOnDemand (bool on) { v4Open = on; }   // (M-5)
    bool openOnDemand() const { return v4Open; }
  private:
    bool anyShown() const { return ! shownTabs.empty() || v4GateOnly; }
    float dialUnits = 12.0f;                 // (D1) the knobs' dial now (resized())
    bool graphOnTop = false, noRoom = false, compact = false;
    PixButton moreBtn { "EXPAND" };          // (item 1, option B) a short section: all of the modulator's controls on the whole FX page
    bool cramped = false;                    // (resized) the body has no room for what the tab shows (ADD, the GATE's steps)
    int lastWant = -1;                       // (refresh) the height it last wanted (heightFor)
    float dialCap = kModDialMax;             // (D1: consistent sizes) the effect's own dial now - the section's knobs no larger
    enum class Arr { Top, Side, Bare, Row, NoRoom };
    struct Layout { Arr arr = Arr::NoRoom; float dial = 12.0f; int cw = 0, ch = 0, cols = 1, rows = 1; bool strip = false; int stripW = 0; };
    Layout plan (int bodyW, int bodyH) const;   // (D1) the arrangement and dial for a body of this size
    juce::Rectangle<float> gateInfo;
    // the controls: knobs and keys, laid out as the effect's own grid (12 units); what each one does is set by refresh()
    struct Knob { std::unique_ptr<PixSlider> s; std::function<void (float, bool)> set; int route = -1; int modParam = -1; };   // (D8: which control - links)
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
    // (Production Workflow D8) right-click on a modulator's knob: another modulator moves it (never one that it moves, directly or not)
    void showKnobMenu (int knob);
    std::vector<juce::String> lastMenu;   // (tests: knobMenuItems)
public:
    bool menuQuiet = false;               // (tests: knobMenuItems lists without opening the menu)
private:
public:
    bool linkFrom (int fromMod, int param);         // (D8; tests) modulator fromMod moves this one's control `param`; false: refused
    bool unlinkFrom (int fromMod, int param);
    int  knobModParam (const juce::String& name) const;   // (tests) the control a knob shows (-1 none)
    bool knobLinked (const juce::String& name) const;     // (tests) its M mark: a modulator moves it
    juce::StringArray knobMenuItems (const juce::String& name);   // (tests) what its right-click offers
private:
    void configureControls (const Modulator&, int m);
    void addKnob (const juce::String& name, float value, std::function<juce::String (float)> fmt, std::function<void (float, bool)> set, bool bipolar = false, float def = 0.5f, int route = -1);
    void addKey (const juce::String& name, bool on, std::function<void()> click);
    juce::String paramName (int param) const;
    int  notesTrack() const;                 // the track whose notes a new modulator here follows (-1 any)
    void showRouteMenu (int route);
};
} // namespace prv::ui
