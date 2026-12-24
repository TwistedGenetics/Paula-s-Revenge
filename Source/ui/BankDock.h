// Paula's Revenge - (Modulation V4, MOD-V4 B) the modulation dock: a bank's LFO 1-5 and ENV 1-4 at the bottom of a focused page (an
// instrument's EDIT and FX - its own bank; MIXER MODULATION - the mixer's). A source is picked by its tab (one with routes is marked); the
// body shows its graph (ModGraph, drawn from the engine and edited in place), its controls as knobs and the controls it moves, each with
// its amount (bipolar; right-click: INVERT / REMOVE). Everything is edited through BankEdit (one undo step per gesture). The source picked
// here is the one a ring drags, and the one a control's MAP MODULATION highlights after mapping.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "ModGraph.h"

namespace prv::ui
{
class BankDock : public juce::Component
{
public:
    explicit BankDock (PaulaProcessor&);
    ~BankDock() override;

    void setBank (int bank);                 // 0 .. 62 an instrument's, kMixerBank the mixer's (-1: none - the dock says why)
    int  bank() const { return shownBank; }
    void selectSource (int source);          // 0 .. 8 (LFO 1-5, ENV 1-4)
    int  source() const { return sel; }
    void refresh();                          // follows the song (the bank, its routes)
    void tick();                             // live values: the graph's output (repaints only on a change)
    int  preferredHeight() const;            // its header and body at the window's scale

    // (MIXER MODULATION) a mixer ENV's trigger: what plays it - TRACK n, an instrument's notes, or ANY note
    juce::String triggerText() const;
    void setMixerTrigger (int track, int instrument);   // (track 0 .. 15 or -1; instrument 0 .. 62 or -1; both -1: any note)

    // (tests) what it shows
    juce::StringArray tabNames() const;
    bool tabMarked (int source) const;       // the source has routes
    juce::StringArray knobNames() const;
    juce::StringArray routeNames() const;
    PixSlider* knobNamed (const juce::String&) const;
    PixSlider* routeAmount (int row) const;  // a route's amount slider (rows in route order)
    ModGraph& graph() { return *graphView; }
    juce::String statusText() const { return lastStatus; }

    std::function<void (const juce::String&)> onStatus;
    std::function<void (int source)> onSourcePicked;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;   // (a lit tab's LED, over the key)
    void resized() override;

private:
    PaulaProcessor& proc;
    int shownBank = -1, sel = 0;
    std::unique_ptr<PixButton> tabBtn[kBankSources];
    PixButton triggerBtn { "TRIGGER: ANY NOTE" };
  public:
    PixButton previewBtn { "PREVIEW", true };   // (MOD-V4 D, M-10: stopped, the bank's sources run for the markers only - BankPreview)
    PixButton closeBtn { "CLOSE" };             // (M-5) MIXER MODULATION's way back to the mixer as it was (the mixer's bank only)
    std::function<void()> onClose;
  private:
    std::unique_ptr<ModGraph> graphView;
    struct Knob { std::unique_ptr<PixSlider> s; int param = -1; };
    std::vector<Knob> knobs;
    struct Key { std::unique_ptr<PixButton> b; int param = -1; };   // (a switch - SYNC, RETRIG, ONE-SHOT - or LFO SHAPE: a menu)
    std::vector<Key> keys;
  public:
    juce::StringArray keyNames() const;      // (tests)
    PixButton* keyNamed (const juce::String&) const;
    void pickShape (int shape);              // (LFO) SHAPE: SINE .. S&H (0 .. 5)
  private:
    struct RouteRow { int route = -1; juce::String name; std::unique_ptr<PixSlider> amount; };
    std::vector<RouteRow> rows;
    juce::Rectangle<float> headArea, nameArea, routesArea, emptyArea;
    juce::String lastStatus, emptyText;
    ModSource builtFor = ModSource::Off;
    int builtBank = -2, builtSel = -1;
    void say (const juce::String&);
    void rebuildControls();                  // the knobs for the source's kind, the rows for its routes
    void syncValues();                       // their values from the song (no rebuild)
    void showTriggerMenu();
    const Modulator* current() const;
};
} // namespace prv::ui
