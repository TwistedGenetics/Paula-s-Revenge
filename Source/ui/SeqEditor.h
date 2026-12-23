// Paula's Revenge - editing a highlighted range of song positions (shared by the
// sequence panel and the arrange page: one selection, one clipboard)
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "../engine/SongOps.h"
#include "ChoiceBox.h"

namespace prv::ui
{
class SeqEditor
{
public:
    explicit SeqEditor (PaulaProcessor& p) : proc (p) {}

    // called after every change (status may be empty)
    std::function<void (const juce::String&)> onDone;

    // the range is the anchor .. the current position (EditorState::seqAnchor / seqPos)
    int  selStart() const;
    int  selEnd() const;
    int  count() const { return selEnd() - selStart() + 1; }
    void select (int anchor, int cursor);
    void clamp();
    int  anchor() const;     // the fixed end of the range (= seqPos when there's no range)
    bool hasRange() const { return selStart() != selEnd(); }

    void copy();
    void cut();
    void paste();          // inserted after the range (or after the cursor)
    void duplicate();      // a copy straight after the range, which is then selected
    void remove();
    void moveBy (int delta);
    void moveTo (int insertBefore);
    void insertBlock (int block);
    void setBlock (int block);
    // (Beta 3)
    void selectSection (int pos);   // PF-001: every position of the section `pos` is in
    void pasteToBlock();            // PF-014: the copied block's contents into the selected position's block (see pasteClipToBlock)
    void insertNewBlock();          // PF-006: a new empty block (as long as this one), played by a new position after this one
    bool canPaste() const { return ! proc.editorState.seqClip.empty(); }
    // (PG-005) the right-click menu for song position `pos`, the same wherever the song is shown (the ARRANGER, the SONG
    // VIEW page, the SEQUENCE list). `extra`: the caller's own lines, put after the shared ones.
    void showMenu (int pos, std::vector<MenuItem> extra = {});
    // (the SEQUENCE panel's own lines - CLONE IN PLACE, COMBINE, LOOP SELECTION - shown in every copy of the menu)
    static std::function<std::vector<MenuItem> (int pos)>& sharedMenuLines() { static std::function<std::vector<MenuItem> (int)> f; return f; }
    // (Production Workflow items 16 + 50) lines that lead the menu (the song jumps, while the song plays)
    static std::function<std::vector<MenuItem> (int pos)>& sharedTopLines() { static std::function<std::vector<MenuItem> (int)> f; return f; }

private:
    PaulaProcessor& proc;
    // fn changes copies of the sequence and its section dividers (false: leave the song alone); they are swapped in under
    // the lock as one undo step
    bool edit (std::function<bool (std::vector<int>&, std::vector<SongSection>&)> fn, const juce::String& status);
    SeqClip clipboard() const;
    void snapshotBlock (int pos, int positionsCopied);
    void done (const juce::String& s) { if (onDone) onDone (s); }
    static juce::String positions (int n) { return juce::String (n) + (n == 1 ? " POSITION" : " POSITIONS"); }
};
// PASTE TO BLOCK (PF-014): the copied block's contents into block `dest`. `dest` keeps its number, its name and every
// song position that plays it; no block or position is made. One undo step. When the two are of different lengths it
// asks first (take the copy's length, or keep this one's - saying what that leaves out); nothing is cut without being said.
// `done` gets the status line (also when nothing was pasted).
void pasteClipToBlock (PaulaProcessor&, int dest, std::function<void (const juce::String&)> done);
} // namespace prv::ui
