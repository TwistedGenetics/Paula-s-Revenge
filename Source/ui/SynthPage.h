// Paula's Revenge - a plug-in instrument's page: pick the plug-in, its window, output, knobs
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "InstrumentFx.h"
#include "Panels.h"
#include "Learn.h"
#include "UtilityStrip.h"
#include "PluginSearch.h"
#include "PluginEditorArea.h"
#include "PluginParamList.h"   // (MOD-V4 C)

struct Ui2Test;

namespace prv::ui
{
class SynthPage : public juce::Component
{
public:
    explicit SynthPage (PaulaProcessor&);
    ~SynthPage() override;

    std::function<void (const juce::String&)> onFindBreak;   // (NEW-079) the path a missing break was at: the window that finds it
    void useBreak (const juce::String& path, const juce::File&);
    juce::String breakLine() const;   // what the amber line says ("": nothing)
    void keepBreak (int slot);   // (PW.14 review) the file standing in for a missing one is the one wanted
    std::function<void()> onBack;   // (Beta 3.1, PF-018) BACK: the page this one was opened from (CLOSE: the pattern)
    PixButton backBtn { "BACK" };
    std::function<void()> onClose, onChanged, onChords;   // onChords: CHORDS... (the chord table page)
    std::function<void (const juce::String&)> onStatus;
    std::function<void (int target, int param)> onAutomate;   // (MOD-V4 C: a plug-in parameter's AUTOMATE)
    PluginParamList& pluginParamList() { return paramList; }   // (tests)
    std::function<void (int slot)> onOpenFx;   // an instrument FX slot clicked: edit it (the mixer's effect page)
    std::function<void (int slot)> onReplaceFx, onPresetsFx;   // (items 5 + 36) its right-click's REPLACE... / PRESETS...
    std::function<void()> onOpenEqFx;          // EQ: the instrument's EQ AND EFFECTS page
    std::function<void()> onOpenShape;         // FILTER AND ENVELOPES...: the PARAMS page for this plug-in
    std::function<void()> onOpenBuiltin;       // a built-in synth (SUB...): its own page instead of a plug-in window

    void opened (bool browse);      // browse = show the list of instrument plug-ins
    void refresh();
    void tick();
    void openWindow();              // the plug-in's own window (POLAR: its editor shown - in this page, or its window if detached)
    // (TB4 owner feedback, PG-025) POLAR: a hosted plug-in instrument's own editor in this page, with DETACH / ATTACH as on
    // the FX page - the same shared editor area (PluginEditorArea), the place being the instrument. Its KNOBS AND AUTO rows
    // (knobs L Q H W, the track's AUTO A / B) fold to a key to make room, shown in place of the editor when opened. Other
    // skins, built-in synths and CHOPPAGE: as before
    void setEmbeddedEditor (bool on);
    bool embedsEditor() const { return embedEditor; }
    bool editorPage() const;        // this page shows an editor area (POLAR, a hosted plug-in instrument, not picking one)
    bool editorEmbedded() const { return editorArea.editor() != nullptr; }
    PluginEditorArea& pluginEditorArea() { return editorArea; }
    void setDetached (bool detach); // DETACH / ATTACH
    void setKnobsOpen (bool open);
    bool knobsOpen() const { return knobsShown; }
    // (Checkpoint 13 review) the expanded editor view: EXPAND folds the info lines, OUTPUT / BEND, FILTER AND ENVELOPES,
    // UTILITY, its FX row and BACK TO INSTRUMENT / CHORDS away to give the editor their room (EXPAND is in the title row; ON moves
    // beside it); EXPAND again: the page exactly as it was. Kept while the app runs
    void setEditorExpanded (bool on);
    bool editorExpanded() const { return expanded; }
    // (v1.01 II) CHOPPAGE: its own panel docked here, filling the page (no window); PLUG-IN PAGE... shows this page
    void updateDock();
    bool dockShown() const;
    bool showPluginPage = false;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    // a docked editor (CHOPPAGE) showing: Cmd+Z / Cmd+Y are its own UNDO / REDO, not the song's
    bool dockedUndoKey (const juce::KeyPress&);
    bool keyStateChanged (bool) override;
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }

    // tests
    UtilityStrip& utilityStrip() { return utility; }
    bool isBrowsing() const { return browsing; }
    bool underTabs = false;   // (PW.7) under LOAD INTO INSTRUMENT's heading and tabs: no heading or CLOSE of its own while picking
    int  choiceCount() const { return (int) choices.size(); }
    void choose (int row);
    void learnKnob (int k);         // 0..3 = L, Q, H, W
    void learnTrackKnob (int k);    // 0 = A (V), 1 = B (J) for the TRACK box's track
    bool isLearning() const { return learner.armed; }
    int  learnTrack() const { return trackBox.getValue() - 1; }
    void toggleOn();                // its ON button (learns on/off while LEARN is armed)

private:
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
    PaulaProcessor& proc;
    std::unique_ptr<juce::Component> dockView;
    struct Away { int slot = 0; juce::String path; juce::File found; bool stands = false; };   // (NEW-079) a break the song names that isn't there, and one of the same name
    std::vector<Away> breaksAway;
    uint32_t breaksSeen = 0;
    void lookAtBreaks();
    PluginEditorArea editorArea { proc.pluginHost };   // (TB4 owner feedback, PG-025) after proc: it uses its host
    PluginParamList paramList { proc };   // (MOD-V4 C, M-9) the plug-in's parameters where its editor was (the editor floats)
    PixButton detachBtn { "DETACH" }, knobsBtn { "KNOBS AND AUTO", true };
    PixButton expandBtn { "EXPAND", true };   // (Checkpoint 13 review; lit while on)
    bool embedEditor = false, knobsShown = false, expanded = false;
    bool expandedNow() const { return expanded && editorPage(); }
    juce::Rectangle<float> editorNote;   // where its editor would be: what is there instead (in its window, too big)
    bool polarPage() const;            // (PW.7) the approved AU/VST page
    void layoutPolar();
    juce::Rectangle<float> polarBox;
    void layoutKnobRows (juce::Rectangle<int> r);   // its knob and TRACK AUTO rows, from the top of r
    InstrumentFxRow fxRow { proc };   // the instrument's own effects (after proc: it uses it)
    UtilityStrip utility { proc };   // WIDTH, MONO BELOW, VOL (= the instrument's VOL)
    juce::Rectangle<float> utilLabel;
    bool browsing = false;
    int shown = -1;
    PixList list;
    PluginSearchBar search;   // type to search, favourites
    int listedTotal = -1;     // (how many there were when listed)
public:
    PluginSearchBar& searchBar() { return search; }   // (tests)
    juce::String rowText (int row) const { return row >= 0 && row < (int) choices.size() ? PluginSearchBar::rowText (choices[(size_t) row]) : juce::String(); }
private:
    std::vector<juce::PluginDescription> choices;
    PixButton rescanBtn { "RESCAN" }, cancelBtn { "CANCEL" };
    PixButton windowBtn { "OPEN PLUG-IN WINDOW" }, changeBtn { "CHANGE PLUG-IN..." }, instrBtn { "BACK TO INSTRUMENT" }, closeBtn { "CLOSE" };
    NumberBox outBox { "OUTPUT", 0, 16, 0 }, bendBox { "BEND", 1, 48, 2 }, trackBox { "TRACK", 1, 16, 1 };
    PixButton learnK[kInstrumentKnobs] { PixButton ("LEARN"), PixButton ("LEARN"), PixButton ("LEARN"), PixButton ("LEARN") };
    PixButton clearK[kInstrumentKnobs] { PixButton ("CLEAR"), PixButton ("CLEAR"), PixButton ("CLEAR"), PixButton ("CLEAR") };
    PixButton learnA { "LEARN AUTO A (V)" }, learnB { "LEARN AUTO B (J)" };
    PixButton onBtn { "ON", true };   // the instrument switched on / off
    PixButton chordsBtn { "CHORDS..." };
    PixButton shapeBtn { "FILTER AND ENVELOPES...", true };   // (lit: one of them is on)
    juce::Rectangle<float> shapeInfo;
public:
    PixButton& shapeButton() { return shapeBtn; }   // (tests)
    InstrumentFxRow& effectsRow() { return fxRow; }
private:
    ParamLearner learner;           // what: 0..3 instrument knobs, 10 + k track knobs
    std::map<int, int> heldKeys;
    juce::Rectangle<float> titleArea, infoArea, knobArea[kInstrumentKnobs], trackArea;
    bool infoBeside = false;   // (PW.6: the info line beside the title - the plug-in page with its dials)
    juce::String lastScan;

    Instrument& inst();
    void setBrowsing (bool);
    void refreshList (bool keepPlace = false, const std::string& toggledKey = {});   // (item 35: keepPlace - a favourite changed: the list stays put)
    std::vector<float> readParams();
    void learned (int param);
};
} // namespace prv::ui
