// Paula's Revenge - graphical AUTOMATION: under the pattern (in place of the spectrum), the current
// track's controls on the left and the selected one's envelope for the current block on the right,
// with the play line going across it. Points, lines or curves; double-click adds or removes a point,
// drag moves one; DRAW paints, LINE draws a straight ramp; SNAP to lines or beats; COPY / PASTE.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "Panels.h"
#include "ChoiceBox.h"

struct Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)

namespace prv::ui
{
class AutomationPanel : public juce::Component
{
    friend struct ::Ui2Test;
public:
    explicit AutomationPanel (PaulaProcessor&);

    std::function<void (const juce::String&)> onStatus;
    std::function<void (int height)> onResize;   // the top edge dragged: the panel's new height

    enum class Tool { Edit, Draw, Line };
    enum class Snap { Off, Lines, Beats };
    struct Target { int target = -1, param = -1; juce::String name, shortName; };

    void refresh();                 // the block, the track or the song changed
    void tick();                    // the play line
    int  block() const;
    const std::vector<Target>& targets() const { return list; }   // what the list shows now
    int  selectedTarget() const { return selRow; }
    void selectTarget (int row);
    bool show (int target, int param);
    bool follow (int target, int param);   // (v0.92) a control was moved: pick it (keeping the search, if it's in the list)
    juce::String selectedName() const { return selRow >= 0 && selRow < (int) list.size() ? list[(size_t) selRow].name : juce::String(); }
    juce::String selectedShortName() const { return selRow >= 0 && selRow < (int) list.size() ? list[(size_t) selRow].shortName : juce::String(); }   // (as the list shows it)
    const AutoLane* selectedLane() const { return lane(); }   // (tests)   // (v0.86) pick this control's envelope (false: not in the list)
    void setTool (Tool t);
    void setSnap (Snap s);
    void setShape (AutoShape);
    void setQuery (const juce::String& q);
    void setAutomatedOnly (bool);
    void copyLane();
    void pasteLane();
    void clearLane();
    // (Test Build 4, PF-025 / issue #3) a lane BYPASSED is kept and saved but not played (a grey star; active: a cyan star).
    // These act on a control's lane in the block on screen, whichever control the list has picked; each is an undo step.
    bool setLaneBypass (int target, int param, bool bypass);
    bool clearLaneFor (int target, int param);
    bool laneBypassed (int target, int param) const;
    // the lane's actions for a control's right-click (its EDIT / BYPASS or ENABLE / CLEAR), empty when the block has no
    // envelope for it; goTo shows its envelope (the editor opens the AUTOMATION panel on it)
    std::vector<MenuItem> laneMenuItems (int target, int param, std::function<void()> goTo);
    void showRowMenu (int row);
    // (Test Build 4, issue #4) REC AUTO with a plug-in's own control: a point at the play position of the block playing, in
    // that control's envelope (made if needed, named `name`). A pass (REC AUTO on, EDIT on, playing) is one undo step per
    // block it writes into; what it passes over is replaced - the hand's take wins. endRecordPass: REC AUTO / playback ended.
    bool recordPoint (int target, int param, float value, const juce::String& name);
    void endRecordPass();
    // a control whose moves are recorded as a pattern command (a track's V / J knob, a plug-in instrument's L / Q / H / W):
    // never written as an envelope too (issue #4: no automation applied twice)
    bool recordedAsCommand (int target, int param) const;
    static juce::Colour activeStar() { return pc (0xff22d3ee); }    // cyan
    static juce::Colour bypassedStar() { return pc (0xff8a9099); }  // grey
    const AutoLane* lane() const;   // the selected target's envelope in this block (null = none)
    // the graph's coordinates (tests): a position and value as a point on the graph, and back
    juce::Point<float> toScreen (double pos, float value) const;
    double posAt (float x) const;
    float  valueAt (float y) const;
    juce::Rectangle<int> graphBounds() const { return graph.toNearestInt(); }
    static constexpr int kGrab = 6;   // the top edge's grab height (in px units)

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;

    AutoLane* curLane (Block&, int target, int param) const;               // (CP8 review B: the current effect's lane)
    const AutoLane* curLane (const Block&, int target, int param) const;
private:
    PaulaProcessor& proc;
    PixButton hideBtn { "X" };   // (PW.7, POLAR) the panel's own close key
public:
    std::function<void()> onClose;
    void layoutPolar();
private:
    PixList targetList;
    PixButton onlyBtn { "AUTOMATED ONLY", true };
    PixButton shapeBtn[3] { PixButton ("POINTS", true), PixButton ("LINES", true), PixButton ("CURVES", true) };
    PixButton drawBtn { "DRAW", true }, lineBtn { "LINE", true }, snapBtn { "SNAP: LINES" };
    PixButton copyBtn { "COPY" }, pasteBtn { "PASTE" }, clearBtn { "CLEAR" };
    std::vector<Target> list;
    int selRow = 0;
    juce::String query;
    bool automatedOnly = false;
    Tool tool = Tool::Edit;
    Snap snap = Snap::Lines;
    AutoShape newShape = AutoShape::Lines;
    bool switchAt (int target, int param) const;   // (PW.21)
    juce::Rectangle<float> graph, header, searchArea;
    juce::Point<float> readoutAt;
    int shownBlock = -1, shownTrack = -1;
    float playPos = -1;
    // a drag in progress
    enum class Drag { None, Point, Bend, Paint, Line, Resize } drag = Drag::None;
    int dragPoint = -1, selPoint = -1;
    double lineFromPos = 0; float lineFromValue = 0;
    juce::Point<float> lineTo;
    int resizeFrom = 0;
    double paintLastPos = -1; float paintLastValue = 0;   // DRAW: where the last mouse move painted
    juce::String readoutText;
    static std::vector<AutoPoint> clip;   // COPY / PASTE (between blocks and controls)
    std::vector<int> recBlocks;           // (REC AUTO) the blocks this pass has an undo step for
    struct RecLast { int block, target, param; float pos, value; };
    std::vector<RecLast> recLast;         // (REC AUTO) each control's last point this pass

    void rebuildList();
    juce::String valueText (float v) const;
    double snapPos (double pos) const;
    int  pointNear (juce::Point<float>) const;
    AutoLane& laneForEdit (const juce::String& what, bool merge);   // makes it if needed (an undo step)
    void tidy (AutoLane&);
    int  lines() const;
};
} // namespace prv::ui
