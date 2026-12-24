// Paula's Revenge - (Modulation V4, MOD-V4 C) a hosted plug-in's exposed parameters, in the page where its editor used to be (the editor itself
// floats in its own window, M-9): every parameter with its value, a search, and LEARN - move a control in the plug-in's window and it is
// picked here. Right-click a parameter: MAP MODULATION (the bank of whoever owns the plug-in, named by the parameter's ID - BankEdit) and
// AUTOMATE. The plug-in is only read here, never changed; it is looked up afresh each time (no pointer kept across a reload).
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "ChoiceBox.h"   // (MenuItem)

namespace prv::ui
{
class PluginParamList : public juce::Component, private juce::ListBoxModel, private juce::Timer
{
public:
    explicit PluginParamList (PaulaProcessor&);
    ~PluginParamList() override;

    void setTarget (int target);             // a slot holding a plug-in, or kAutoInstrumentBase + instrument (a plug-in instrument); -1: none
    int  target() const { return tgt; }
    void refresh();                          // the plug-in's parameters again, through the search
    void setSearch (const juce::String&);
    void setLearn (bool);
    bool learning() const { return learn; }
    int  selectedParameter() const { return picked; }   // its index in the plug-in (-1: none)
    juce::StringArray shownNames() const;    // (tests) the rows' names, in order
    std::vector<MenuItem> rowMenuItems (int paramIndex);   // (tests) a parameter's right-click
    void tickLearn();                        // (tests: the timer's work, now)
    std::function<void (int target, int param)> onAutomate;
    std::function<void (const juce::String&)> onStatus;

    void resized() override;
    void paint (juce::Graphics&) override;

private:
    PaulaProcessor& proc;
    int tgt = -1, picked = -1;
    bool learn = false;
    juce::TextEditor search;
    PixButton learnBtn { "LEARN", true };
    juce::ListBox list;
    std::vector<int> rows;                   // the parameter indices shown
    std::vector<float> lastValues;           // (LEARN) each parameter's value at the last look
    juce::Rectangle<float> headArea;
    juce::AudioPluginInstance* instance() const { return proc.hostedInstanceFor (tgt); }
    juce::String nameOf (int index) const;
    // ListBoxModel
    int  getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void timerCallback() override { tickLearn(); }
};
} // namespace prv::ui
