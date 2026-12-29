// Paula's Revenge - (Modulation V4, MOD-V4 C) a hosted plug-in's exposed parameters, in the page where its editor used to be (the editor itself
// floats in its own window, M-9): every parameter with its value, a search, and LEARN - move a control in the plug-in's window and it is
// picked here. Right-click a parameter: MAP MODULATION (the bank of whoever owns the plug-in, named by the parameter's ID - BankEdit) and
// AUTOMATE. (PW.6, the approved design) in front of that list, FIVE DIALS of this plug-in's own: LEARN one, move a control in the plug-in's
// window, and the dial is that parameter - its name, its value, its modulation ring - remembered by the parameter's ID in the song. The whole
// list is opened with ALL PARAMETERS. The plug-in is only read here (but for a dial turned), never changed; it is looked up afresh each time (no pointer kept across a reload).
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
    float extraKeyW = 0.0f;   // (PW.7, POLAR) room kept at the right of its heading for a page's own key (OPEN PLUG-IN WINDOW), reference pixels
    explicit PluginParamList (PaulaProcessor&);
    void lookAndFeelChanged() override;   // (PW.9: its search box in the scheme's colours)
    ~PluginParamList() override;

    void setTarget (int target);             // a slot holding a plug-in, or kAutoInstrumentBase + instrument (a plug-in instrument); -1: none
    void setLane (int instrument, int lane, int insert);   // (item 34) a plug-in on a DRUM LAB's lane: what moves its dials is the lab's own parameters, so only a parameter on a dial is modulated or automated
    int  target() const { return tgt; }
    void refresh();                          // the plug-in's parameters again, through the search
    void setSearch (const juce::String&);
    void setLearn (bool);
    // (PW.6) the dials: k 0 .. 4
    void learnDial (int k);                  // the next control moved in its window becomes dial k (again: stops)
    int  learningDial() const { return learnFor; }
    PixButton& dialLearnKey (int k) { return *dialLearn[(size_t) juce::jlimit (0, kHostDials - 1, k)]; }   // LEARN / CHANGE; CANCEL while it listens
    void assignDial (int k, int paramIndex); // (-1: cleared) one undo step
    int  dialParameter (int k) const;        // the parameter's index now (-1: none learned; -2: the plug-in no longer has it)
    PixSlider& dial (int k) { return *dials[(size_t) juce::jlimit (0, kHostDials - 1, k)]; }
    std::vector<MenuItem> dialMenuItems (int k);
    void setListShown (bool);                // ALL PARAMETERS
    bool listShown() const { return wide; }
    bool learning() const { return learn; }
    int  selectedParameter() const { return picked; }   // its index in the plug-in (-1: none)
    juce::StringArray shownNames() const;    // (tests) the rows' names, in order
    std::vector<MenuItem> listMenuItems (int paramIndex);  // (R03) ... and PUT IT ON DIAL 1 .. 5
    std::vector<MenuItem> rowMenuItems (int paramIndex);   // (tests) a parameter's right-click
    void tickLearn();                        // (tests: the timer's work, now)
    // (PW.6 corrections, R03) LEARN goes by the hand: the control the plug-in says was grabbed, once it moves. A plug-in that says nothing of
    // the kind: the one parameter that moved - never one the song moves (a route, an envelope, a knob command, a MACRO), one that was moving
    // by itself, or a meter - and when several did, none is taken: it says so and goes on listening
    bool cancelLearn();                      // Esc, LEARN again, another plug-in, the page left (false: nothing was armed)
    void pickForDial (int k);                // LEARN with the whole list open: a row clicked is taken as well
    static bool movedBySong (const PaulaProcessor&, int target, int param);
    std::function<void (int target, int param)> onAutomate;
    std::function<void()> onOpenWindow;       // (LEARN: its window, in front)
    std::function<void (const juce::String&)> onStatus;

    void resized() override;
    void paint (juce::Graphics&) override;

private:
    PaulaProcessor& proc;
    int tgt = -1, picked = -1, laneIns = -1, laneAt = 0;   // (laneAt: its first dial, as the lab's parameter)
    int modTarget() const { return laneIns < 0 ? tgt : kAutoInstrumentBase + laneIns; }
    int modParam (int paramIndex) const;     // (-1: on a lane, and on none of its dials)
    bool learn = false, watching = false;
    juce::TextEditor search;
    PixButton learnBtn { "LEARN", true };
    juce::ListBox list;
    PixButton allBtn { "ALL PARAMETERS", true };
    std::unique_ptr<PixSlider> dials[kHostDials];
    std::unique_ptr<PixButton> dialLearn[kHostDials];
    int learnFor = -1;
    bool wide = false;
    juce::Rectangle<float> dialsArea, listArea;
    const std::vector<HostDial>* dialList() const;
    void syncDials();
    juce::String fullName (int paramIndex) const;
    std::vector<int> rows;                   // the parameter indices shown
    std::vector<float> lastValues, heldFrom; // (LEARN) each parameter's value at the last look, and where it was at rest
    std::vector<int> restless;               //   ... looks left before one that moved by itself counts again
    std::vector<int> grabbed;                //   ... grabbed by hand since LEARN was pressed
    int settle = 0, grace = 0;               //   ... looks spent finding what moves by itself; looks to wait for a gesture
    bool wasPlaying = false;
    void restartLearn();
    void learned (int paramIndex);
    int  handMoved (juce::AudioPluginInstance&);
    void visibilityChanged() override { if (! isVisible()) cancelLearn(); }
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
