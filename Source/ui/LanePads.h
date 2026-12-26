#pragma once
#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "SeqEditor.h"

struct Ui2Test;

namespace prv::ui
{
// THE ARRANGER (PG-009; was THE LANE): the whole song along a strip over the pattern - one column per song position, a clip
// per track in its section's colour with its notes drawn small inside, the position being edited
// ringed and (playing) a playhead running through. Click a column to go to that position.
class ArrangeLane : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp)
public:
    explicit ArrangeLane (PaulaProcessor&);
    std::function<void (int pos)> onPick;          // a column clicked: go to that song position
    std::function<bool (int pos)> onPlayingPick;   // (items 16 + 50) a section's name clicked while the song plays: a song jump (true: taken)
    // (Beta 3: PF-001 / PF-002 / PG-003 / PG-005) the arranger edits the song too
    std::function<void (const juce::String& status)> onChanged;   // the selection or the song changed (status may be empty)
    std::function<void()> returnFocus;                              // hand the keyboard back (to the pattern)
    std::function<void()> toPage;                                    // (Beta 3.1) Return / Esc: the keyboard goes back to the page
    std::function<void (const juce::KeyPress&)> keyToPage;          // (PB-002) a plain Delete belongs to the page being edited
    int  preferredHeight() const;                  // (header and a row per track shown)
    int  columnAt (float x) const;                 // the song position under x (-1 = none)
    juce::Rectangle<float> columnRect (int pos) const;   // (empty when not shown)
    int  tracksShown() const;
    int  firstColumn() const { return first; }
    void tick();                                   // repaints when the playhead or position moved
    SeqEditor& seqOps() { return ops; }
    void renameSectionAt (int pos);                // (PG-003) its name in a box where it stands (no section there: a new one)
    // (Beta 3.1) markers and block names edited where they stand; the scroll bar; the new-block cell
    void editMarker (int start, int end);          // end >= start: made from a highlight (covers start..end)
    void renameBlockAt (int pos);
    int  markerNameAt (float x) const;
    float markerRowH() const;                      // (where the marker row ends, from the top)
    float markerRowTop() const;                    // (PW.7: under the approved strip's own title; 0 elsewhere)
    std::function<void()> onHide;                  // HIDE (POLAR's title row)
    void resized() override;
    void visibilityChanged() override { resized(); }
    float scrollH() const;
    juce::Rectangle<float> scrollThumb() const;    // (empty: the whole song fits)
    juce::Rectangle<float> newBlockCell() const;   // (empty: not in view)
    void scrollTo (int firstColumn);
    juce::TextEditor* nameBox() const { return nameEdit.get(); }   // (tests)
    int  dropPosition() const { return dropAt; }   // (tests) where a drag would put the highlight (-1: no drag)

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }

private:
    PaulaProcessor& proc;
    SeqEditor ops { proc };
    std::unique_ptr<juce::TextEditor> nameEdit;
    PixButton hideBtn { "HIDE", true };
    bool polar() const;
    float x0() const;                              // where the first column starts
    void paintPolar (juce::Graphics&);
    juce::Colour polarSection (int pos) const;
    int first = 0;            // the first position shown
    int lastKey = -1;
    // a press on the highlight drags it to a new place; a press elsewhere drags out a new highlight
    int dragFrom = -1, dropAt = -1;
    bool dragging = false, selecting = false, pressedInside = false;
    bool scrollDrag = false; float scrollGrab = 0;
    float lastDragX = 0;      // (Beta 3.1) where the drag is: the strip scrolls steadily while it is held at an edge
    EdgeScroller edgeScroll;
    ScrollSteps wheel;         // (PG-017) the wheel and trackpad, a column at a time at a controlled rate
    void placeDrag();
    float colW() const;
    float headerH() const;
    int visibleColumns() const;
    int currentPos() const;
    void keepVisible (int pos);
    void changed (const juce::String& status) { repaint(); if (onChanged) onChanged (status); }
    juce::Colour sectionColour (int pos, int track) const;
    juce::String sectionNameAt (int pos) const;   // a section starting here ("" = none)
};

// THE PADS: sixteen pads, one instrument each (four banks: 1-16, 17-32, 33-48, 49-63). A pad plays
// its instrument at C of the octave (EDIT on: writes it at the cursor, as a key would) and lights
// whenever its instrument plays.
class PadPanel : public juce::Component, private juce::Timer
{
public:
    explicit PadPanel (PaulaProcessor&);
    ~PadPanel() override;
    std::function<void (int instrument)> onPadDown;
    std::function<void()> onPadUp;
    std::function<void()> onBank;                 // the bank changed
    juce::Rectangle<float> padRect (int i) const; // pad 0..15 of the bank shown
    int  padAt (juce::Point<float>) const;        // -1 = none
    int  bank() const;
    void setBank (int b);
    float flashOf (int i) const { return i >= 0 && i < 16 ? flash[i] : 0.0f; }
    int  heldPad() const { return held; }
    int  columns() const;                         // 4 (four by four) or 8 (two rows of eight, somewhere wide)
    int  preferredHeightFor (int width) const;    // (two rows of eight)

    PixButton bankDown { "-" }, bankUp { "+" };

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    PaulaProcessor& proc;
    float flash[16] {};
    int lastNotes[kMaxTracks] {};
    int held = -1;
    juce::Rectangle<float> padArea() const;
    float sideW() const;
    bool isStrip() const;
    float titleH() const;
    void timerCallback() override;
};
} // namespace prv::ui
