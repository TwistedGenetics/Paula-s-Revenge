// Paula's Revenge - side and bottom panels
#pragma once
struct Ui2Test;   // (the UI-2 acceptance tests: tools/gui_audit/ui2_test.cpp)

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "SeqEditor.h"
#include "../engine/SongOps.h"

namespace prv::ui
{
// Scrollable list drawn with the pixel font (sequence + instrument lists)
class PixList : public juce::Component, public juce::TooltipClient, private juce::Timer
{
    struct Ticker : juce::Timer { std::function<void()> fn; void timerCallback() override { if (fn) fn(); } } ticker;   // (scrolling names)
public:
    std::function<int()> getNumRows;
    std::function<juce::String (int)> getRowText;
    std::function<bool (int)> isRowDim = [] (int) { return false; };
    std::function<void (int, const juce::MouseEvent&)> onClick;
    std::function<void (int)> onDoubleClick;
    std::function<void (int from, int to)> onMove;   // set to allow drag-to-reorder
    // optional range highlighting: rows drawn as highlighted; whether a drag from a row
    // moves it (else the drag highlights a range, reported row by row)
    std::function<bool (int)> isRowInRange;
    std::function<bool (int)> dragMoves;
    std::function<void (int row)> onDragSelect;
    std::function<void (int row)> onHover;           // the row under the mouse (-1 = none)
    std::function<juce::Colour (int)> getRowStripe;   // a coloured stripe at the row's left edge (transparent = none)
    std::function<juce::Colour (int)> getRowStar;     // (Test Build 4) a star in the row's left gutter in this colour (transparent = none)
    std::function<void()> onRelease;                  // the mouse let go (after a click on a row)
    bool grabSelects = false;                         // (Beta 3.1) a drag on a row moves it; one begun in the grab column highlights
    bool dragged() const { return reordering; }       // (in onRelease: was that a drag?)
    std::function<void (int, float)> onDoubleClickAt; // a double-click and its x (if set, instead of onDoubleClick)
    float textX() const { return pxText() * 8.0f; } // where the rows' text starts
    // (UI-2) MUTATOR / POLAR on the main window: taller rows, larger text, a screen well (set by the panel's layout)
    float modernRowH = -1, modernTextPx = -1;
    bool isModern() const;
    float pxText() const { return isModern() ? modernTextPx : Theme::px; }
    float rowY (int row) const { return rowOrigin (row).y; }   // (may be off the list)
    // COLUMNS: the rows run down the first column, then the next (SHOW ALL on the sequence)
    int columns = 1;
    int rowsPerColumn() const { return std::max (1, (int) (getHeight() / rowHeight())); }
    float columnWidth() const { return ((float) getWidth() - barWidth()) / (float) std::max (1, columns); }
    juce::Point<float> rowOrigin (int row) const
    {
        const int i = row - scroll, rpc = rowsPerColumn();
        if (columns <= 1 || i < 0) return { 0.0f, (float) i * rowHeight() };
        return { (float) (i / rpc) * columnWidth(), (float) (i % rpc) * rowHeight() };
    }
    int  rowAtPoint (juce::Point<float>) const;
    int  shownRows() const { return visibleRows(); }
    int selected = 0;
    int playing = -1;   // row marked with a play arrow

    // optional: section dividers with a label on the right; clicks there go to onTagClick
    std::function<juce::String (int)> getRowTag;     // non-empty = a divider above this row
    std::function<bool (int)> isRowLooped;           // marked at the left edge
    std::function<void (int)> onTagClick;
    std::function<juce::String (int)> getRowName;    // a name shown after the row's text, before any section label
    // PICTURES: a small picture at the row's right end (an instrument's waveform), in the room the text leaves
    std::function<void (juce::Graphics&, int row, juce::Rectangle<float>)> paintRowPicture;
    float rowPictureW = 0;                           // its width (0 = none)
    // (Production Workflow items 22 + 54) a status zone at the row's right end, before the picture (rowStatusW 0 = none); cut to
    // what the row's text leaves
    std::function<void (juce::Graphics&, int row, juce::Rectangle<float>)> paintRowStatus;
    float rowStatusW = 0;
    float tagZoneX = -1;                             // x where the label zone starts (-1 = none)
    // NAME ZONE (the sequence): the row's name drawn from nameX to nameEndX (too long: it scrolls, on the
    // playing / selected / hovered row), then getRowNumber's text at numberX, then the section zone
    std::function<juce::String (int)> getRowNumber;
    // (Production Workflow item 43) a mark after the number - a chain link and "x3" when the row's block is played more than once -
    // and a row's tooltip (where else it plays)
    std::function<juce::String (int)> getRowBadge, getRowTooltip;
    juce::String getTooltip() override { return getRowTooltip && hoverRow >= 0 ? getRowTooltip (hoverRow) : juce::String(); }
    float nameX = -1, nameEndX = -1, numberX = -1;
    float nameScroll (int row, const juce::String& name) const;   // how far (pixels) the name is scrolled now
    // where a drag moves rows: only from x < grabX (the position numbers) when set; a drag anywhere else
    // highlights. Clicks open the section label only on the label itself.
    float grabX = -1;
    bool  onTag (int row, float x) const;
    static double& testClockMs() { static double t = -1.0; return t; }   // tests: the time the scrolling uses (-1 = the real one)
    int  hoverRow = -1;
    int  hoverTagRow = -1;
    // (PW.7) POLAR: the approved row, drawn by the list's owner in the row's own box (its face - selected, highlighted - is drawn already)
    std::function<void (juce::Graphics&, int row, juce::Rectangle<float>)> paintPolarRow;
    float polarRowH = 31.0f;   // (PW.7) reference pixels
    bool isPolarRows() const;
    void plainPolarRow (juce::Graphics&, int row, juce::Rectangle<float>);
    float nameWidth (const juce::String&) const;   // a name as this list draws it

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void ensureVisible (int row);
    // the list keeping a row in view by itself (the song playing, the current instrument): not while you're
    // scrolling it or the mouse is over it - it waits a few seconds after you scroll, so it doesn't spring back
    void follow (int row);
    juce::uint32 userScrollAt = 0;
    void scrollBy (int rows);
    int  scrollTop() const { return scroll; }                       // (item 35) the first row shown
    void setScrollTop (int row) { scroll = juce::jlimit (0, maxScroll(), row); repaint(); }
    float rowHeight() const;

private:
    int scroll = 0;
    ScrollSteps wheel;
    EdgeScroller edgeScroll;
    juce::Point<float> lastDragPos;
    int repeatDir = 0;            // arrow button held: -1 up, +1 down
    int dragRow = -1, dropRow = -1;
    bool reordering = false, rangeDragging = false;
    float thumbGrab = -1.0f;      // y offset inside the thumb while dragging it
    int rowAt (float y) const;
    int visibleRows() const { return rowsPerColumn() * std::max (1, columns); }
    int maxScroll() const;
    float barWidth() const;
    juce::Rectangle<float> barArea() const { return getLocalBounds().toFloat().removeFromRight (barWidth()); }
    juce::Rectangle<float> upArrow() const { return barArea().removeFromTop (barWidth()); }
    juce::Rectangle<float> downArrow() const { return barArea().removeFromBottom (barWidth()); }
    juce::Rectangle<float> track() const { return barArea().reduced (0, barWidth()); }
    juce::Rectangle<float> thumb() const;
    void timerCallback() override;
};

class SequencePanel : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
public:
    // (Production Workflow item 43) where the song plays the block of a position; show them all; go to the next one
    std::vector<int> occurrencesOf (int pos) const;
    void showOccurrences();
    void nextOccurrence();
    SequencePanel (PaulaProcessor&, std::function<void()> changed);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    SeqEditor& editor() { return ops; }
    // (Beta 3.1) a block's name and a marker's name edited in the row (a double-click on the name; a click on the marker)
    void renameBlockAtRow (int row);
    void renameMarkerAtRow (int row);
    juce::Rectangle<int> blockNameZone (int row) const;
    juce::Rectangle<int> markerZone (int row) const;
    juce::TextEditor* nameBox() const { return nameEdit.get(); }   // (tests)
    std::unique_ptr<juce::TextEditor> nameEdit;
    std::function<void()> returnFocus;   // hand the keyboard back (to the pattern)

private:
    PaulaProcessor& proc;
    std::function<void()> changed;
    PixList list;
    PixButton insBtn { "ADD" }, newBtn { "NEW" }, delBtn { "DEL" };
    void insertPosition (bool newBlock);
    void stepTo (int position, bool stretch);   // (PW.12) the arrow keys
    int pressedInRange = -1;   // (Beta 3.1) a press inside the highlight, not yet a drag
    PixButton upBtn { juce::String::charToString ((juce::juce_wchar) 3) }, downBtn { juce::String::charToString ((juce::juce_wchar) 4) };
    PixButton cloneInPlaceBtn { "CLONE IN PLACE" }, arrangeBtn { "SONG VIEW" };
    NumberBox blockBox { "BLOCK", 0, 255, 0 };
    PixButton loopSectBtn { "LOOP SECTION", true }, loopSelBtn { "LOOP SELECTION", true };
    PixButton cutBtn { "CUT" }, copyBtn { "COPY" }, pasteBtn { "PASTE" }, dupBtn { "DUPLICATE" };
    SeqEditor ops { proc };
public:
    std::function<void (const juce::String&)> pushStructUndo;
    std::function<void()> openArrange;
    std::function<void()> openBlock;   // (v0.79) a double-click: that block, on the pattern page
public:
    // SHOW ALL (in the title bar): the sequence gets the whole sidebar, the other panels fold to their titles
    PixButton wholeBtn { "SHOW ALL", true };
    // (PG-009) ARRANGER, on the main window: the song as clips over the pattern (was THE LANE, reached from a menu). In the
    // title bar: the main window's own rows have no room for another key at the default size.
    PixButton arrangerBtn { "ARRANGER", true };
    PixButton editMenuBtn { "EDIT" };   // (UI-2, MUTATOR / POLAR) CUT, COPY, PASTE, DUPLICATE, LOOP SELECTION
    // (Production Workflow item 46, PG-041, POLAR) NOTES beside EDIT: the song's own notes (SONG NOTES, PF-021) - the same page as the
    // main menu's, lit while it is open; not BUGS & REQUESTS
    PixButton notesBtn { "NOTES", true };
    std::function<void()> openNotes;
    std::vector<std::pair<juce::String, std::function<void()>>> editMenuItems();   // (EDIT's menu; SONG NOTES leads it when NOTES has no room)
    std::function<void (bool)> onShowAll;
    int visibleListRows() const { return list.getHeight() > 0 ? list.shownRows() : 0; }
    int listColumns() const { return list.columns; }
    int rowsPerListColumn() const { return list.rowsPerColumn(); }
    void layoutList();   // the columns (SHOW ALL) and each row's zones
    std::function<void (const juce::String&)> onStatus;
    void moveSelected (int delta);
    void cloneInPlace();          // (the highlighted positions when there's a highlight - item 42)
    void cloneRangeInPlace();
    void pickPosition (int r);        // (PW.4 C07: Cmd-click - this position into the picked set or out of it; tests)
    void clonePickedInPlace();        // (PW.4 C07: CLONE IN PLACE on the picked positions)
    void combineSelection();                 // COMBINE: the highlighted positions' blocks into one new block
    void setLoopSelection (bool on);         // LOOP SELECTION: song play loops the highlighted positions
    PixList& listView() { return list; }     // (tests)
    SeqEditor& seqOps() { return ops; }      // (tests)
    void selectPosition (int row);   // same as clicking it in the list
    // (Production Workflow items 16 + 50) while the song plays: a click on a position asks the editor for a song jump first (true:
    // taken); the position menu's JUMP lines (how: 0 when this block ends, 1 now, -1 call it off) and the click setting
    std::function<bool (int pos)> onPlayingClick;
    std::function<void (int pos, int how)> onSongJump;
    std::function<void()> onJumpClickSetting;
    std::function<juce::String()> jumpClickName;
    bool songPlaying() const;
    void nameBlockAt (int row);      // BLOCK NAME... for the block at that song position
};

// Add / rename / remove the section divider at sequence position `pos` (asks in a small window).
// `done` gets a status message when something changed.
void editSectionDialog (PaulaProcessor&, int pos, std::function<void (const juce::String&)> done);
void editBlockNameDialog (PaulaProcessor&, int block, std::function<void (const juce::String&)> done);   // the block's name (an undo step)
void setBlockName (PaulaProcessor&, int block, const juce::String& name);
// Point the player's section loop at the selected position's section (or turn it off)
void syncSectionLoop (PaulaProcessor&);

class BlockPanel : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
public:
    BlockPanel (PaulaProcessor&, std::function<void()> changed);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PaulaProcessor& proc;
    std::function<void()> changed;
    NumberBox current { "BLOCK", 0, 255, 0 };
    NumberBox lines { "LINES", 1, 256, 64 };
    PixButton doubleBtn { "X2" }, halveBtn { "1/2" };
    PixButton newBtn { "NEW" }, cloneBtn { "CLONE" }, delBtn { "DEL" };
    PixButton numDownBtn { "NUM -" }, numUpBtn { "NUM +" };
    PixLabel  countLabel;
    PixButton gridBtn { "GRID 4" };   // (v0.92) in the title bar: the pattern's highlighted lines
    PixButton pagePrevBtn { juce::String::fromUTF8 ("\xe2\x97\x80") }, pageNextBtn { juce::String::fromUTF8 ("\xe2\x96\xb6") };   // (PW.19) the part of the block before / after, with its number and its lines between them
    juce::Rectangle<float> pagerArea; juce::String pagerText;
    PixButton pageViewBtn { "SCROLL" };   // (PF-004) in the title bar: how much of the block the pattern shows (FULL, 1/2, 1/4, 1/8)
    PixButton moreBtn { "MORE" };     // (UI-2, MUTATOR / POLAR) DEL, NUM -, NUM +
    juce::Rectangle<float> modernCountArea;   // (UI-2) where OF and the block count are drawn
public:
    std::function<void()> onGridMenu;   // GRID: its list, on a click
    void setGridLines (int g) { gridBtn.setButtonText ("GRID " + juce::String (g)); }
    std::function<void()> onPageViewMenu;   // VIEW: its list (PW.19: a click opens it, as the arrow on it says; it stepped through them before)
    std::function<void (int)> onPageStep;   // (PW.19) -1 / +1
    void setPageText (const juce::String& t, bool pages) { if (t != pagerText) { pagerText = t; repaint (pagerArea.getSmallestIntegerContainer()); } pagePrevBtn.setEnabled (pages); pageNextBtn.setEnabled (pages); }
    const juce::String& getPageText() const { return pagerText; }   // (tests, and the next two)
    PixButton& getPagePrev() { return pagePrevBtn; }
    PixButton& getPageNext() { return pageNextBtn; }
    void setPageViewName (const juce::String& n) { const auto t = n == "SCROLL" ? n : "VIEW " + n; if (pageViewBtn.getButtonText() != t) { pageViewBtn.setButtonText (t); resized(); repaint(); } }
    PixButton& getPageViewButton() { return pageViewBtn; }
    PixButton& getGridButton() { return gridBtn; }   // (tests)
    std::function<void (const juce::String&)> pushStructUndo;
    std::function<void()> onDouble, onHalve;
    std::function<void (bool cut)> onCopyBlock;   // right-click menu (the pattern's block clipboard)
    std::function<void()> onPasteBlock;
    void mouseDown (const juce::MouseEvent&) override;   // right-click: the block's menu
    void showBlockMenu();
    // (PG-002) the block's name, typed in the title where it stands (a double-click there, or the menu)
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void renameBlock();
    // (PF-016) PURGE UNUSED BLOCKS: the preview and the question; applyPurge does it (also tests). Returns the blocks deleted.
    void purgeUnusedBlocks();
    // (Production Workflow item 20) CLEAR BLOCK: the current block's notes and commands cleared - the block itself, its lines, name
    // and its places in the song stay. Asks first (and says where else the song plays it); one undo step
    void clearBlockAsk();
    void clearBlockNow (int block);
    int  applyPurge (bool onlyEmpty);
    juce::Rectangle<int> titleArea() const;
    juce::TextEditor* nameBox() const { return nameEdit.get(); }   // (tests)
    std::function<void (const juce::String&)> onStatus;
    std::function<void()> returnFocus;
    // (PB-002, Beta 3.1) the section's own keys; Return / Esc hand the keyboard back to the page (toPage)
    bool keyPressed (const juce::KeyPress&) override;
    void askDeleteBlock();
    std::function<void()> toPage;
private:
    std::unique_ptr<juce::TextEditor> nameEdit;
public:
};

class WaveView : public juce::Component
{
public:
    explicit WaveView (PaulaProcessor& p) : proc (p) {}
    std::function<void()> changed, openEditor, openSample;   // openSample: a click on an empty slot (SAMPLE)
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
private:
    PaulaProcessor& proc;
    int dragging = 0; // 1 = loop start, 2 = loop end
    int sampleAt (float x) const;
};

class InstrumentPanel : public juce::Component
{
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
public:
    void showLayerMenu (int r);              // (v0.95) LAYER: follow a track's notes
    void showLayerTrackMenu (int r, int from);
    void setLayer (int r, int from, int track);   // from -1: off
    static juce::String polarKind (const Instrument&);   // (PW.7) SAMPLE, BL-3, AU ...
    InstrumentPanel (PaulaProcessor&, std::function<void()> changed, std::function<void (const juce::String&)> status);
    // (item 38, PW.12) the list keeps the keyboard once clicked: Up / Down pick, the musical keys play the one picked, Cmd+C / X / V its clipboard, Delete asks
    std::function<void()> returnFocus;
    std::function<void()> toPage;   // (Production Workflow item 38) Return / Esc in the list: the page has the keyboard again
    juce::Component& listComponent() { return list; }   // (item 38: a click in it gives the INSTRUMENTS section the keyboard)
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    void loadSample();
    int  chopToPattern (int instrument);   // CHOP TO PATTERN (right-click an instrument); also tests
    // CHOP TO PHRASE (right-click): division 4 / 8 / 16 / 32 / 64 equal slices, 0 = by its hits, -1 = its own slices;
    // the new phrase's index (-1 = none)
    int  chopToPhrase (int instrument, int division);
    std::function<void (int phrase)> openPhrase;   // (the PHRASES page, on the new one)
    std::function<void()> openBrowser, openSampleEditor, openParams, openSample;   // openSample: SAMPLE (record audio)
    std::function<void (int kind)> openSource;   // the right-click's VST / AU (1), MIDI OUT (2), CV OUT (3)
    void putInstrument (int index, const Instrument&, const FxSlot* fx, const InstMacro* macros, int from, const juce::String& what);
    void letGoOfKeys (bool all);
    std::map<int, int> heldKeys;   // (key code -> its note)
    std::function<void (int instrument)> openReplaceKeep;   // (item 57) REPLACE - KEEP SETTINGS...
    std::function<void()> openBreak;   // the BREAK page
    std::function<void()> openTable;   // (v0.99) its TABLE page
    std::function<void()> openLoadMenu;   // (v0.79) LOAD: what kind of instrument - a sample, a built-in synth, a plug-in...

    std::function<void()> openEqFx;    // EQ/FX: the instrument's own EQ and effects
    std::function<void()> openEq, openFx;   // (Test Build 4, PG-022, POLAR) EQ and FX: the two pages that replace EQ/FX there
    void showPageKeys (bool load, bool edit, bool params, bool eq, bool fx);   // (Feature Update 5; PW item 3) the key of the page that is up lit
    bool keyPressed (const juce::KeyPress&) override;   // up / down: the next instrument; Delete / Backspace go to the page (PB-002)
    bool keyStateChanged (bool) override;               // (PW.12) a musical key let go: its note ends
    void focusLost (FocusChangeType) override;
    bool playKey (const juce::KeyPress&);              // a note key: played, true
    static int noteOfKey (const juce::KeyPress&, int octave);
    bool copyInstrument (int r);                        // (PW.12) Cmd+C / X / V here, and the right-click's lines
    void cutInstrument (int r);
    void pasteInstrument (int r);
    void clearInstrument (const juce::String& what = "CLEAR INSTRUMENT");
    void askClearInstrument();   // (PW.4 C11) Delete in the INSTRUMENTS list: asks first - CLEAR or CANCEL            // (the right-click's CLEAR, the Delete key; tests)
    void soloInstrument (int instrument, bool additive);   // (item 41) SOLO by instrument: the key, MORE's line, tests
    // MY INSTRUMENTS (v0.74): an instrument saved whole to a file (.prvi) in the instruments folder, and back
    bool saveInstrument (int instrument, const juce::String& name);   // (the name prompt's answer; tests)
    void askLoadInstrument (int instrument, const juce::File&);
    bool loadInstrument (int instrument, const juce::File&);
    void renameInstrument (int instrument);                 // (PG-006) its name in a box in its row
    juce::Rectangle<int> nameZone (int row) const;         // where a row's name is (in this panel)
    juce::TextEditor* nameBox() const { return nameEdit.get(); }   // (tests)
    std::unique_ptr<juce::TextEditor> nameEdit;
    // (PF-015) PURGE UNUSED INSTRUMENTS: the preview and the question; applyInstrumentPurgeNow does it (also tests)
    void purgeUnusedInstruments();
    int  applyInstrumentPurgeNow();
    void askSaveInstrument (int instrument);   // SAVE INSTRUMENT...: asks for the name
    std::vector<std::pair<juce::String, std::function<void()>>> moreItems();   // (PG-010) MORE's lines
    void browseInstrument (int instrument);                             // (ANOTHER FILE...)
    std::function<bool (int instrument)> onShowSaved;                  // (PW.7, POLAR) the approved SAVED INSTRUMENTS page (true: shown)
    void showLoadInstrument (int instrument);                          // the folder's instruments, a menu
    static juce::String fileNameFor (const juce::String& name);       // "REESE HIT" -> "REESE HIT.prvi" (safe for files)

private:
    PaulaProcessor& proc;
    std::function<void()> changed;
    std::function<void (const juce::String&)> status;
    PixList list;
    bool polarSample = false;
    juce::Rectangle<float> polarDetail;      // (PW.7) the line under the list: the instrument picked, and its OUT
    PixButton loadBtn { "LOAD" }, editBtn { "EDIT" }, fxBtn { "EQ/FX" }, paramsBtn { "PARAMS" };
    PixButton eqOnlyBtn { "EQ" }, fxOnlyBtn { "FX" };   // (Test Build 4, POLAR: LOAD | EDIT | PARAMS | EQ | FX | LOOP | MORE)
    PixButton clearBtn { "CLEAR" }, nameBtn { "NAME" };   // (not on the panel: the right-click's CLEAR and RENAME (Cmd+R); a double-click opens the instrument)
    int shownInstrument = -1;
    PixButton loopBtn { "LOOP", true };
    PixButton soloBtn { "SOLO", true };   // (Production Workflow item 41, POLAR: beside LOOP; every skin: MORE's SOLO line)
    PixButton moreBtn { "MORE" };     // (UI-2, MUTATOR / POLAR) NAME, CLEAR - the list keeps its height
    // (PW.4 C05) the list's level is the instrument's OUT (after its EQ and effects), in tenths of a dB: -600 = -INF .. +120 = +12 dB. VOL
    // (before the effects: the drive into them) stays on EDIT / PARAMS
    NumberBox vol { "OUT", -600, 120, 0 }, fine { "FINE", -8, 7, 0 }, trans { "TRNS", -24, 24, 0 };
    NumberBox loopStart { "LSTRT", 0, 1, 0 }, loopLen { "LLEN", 0, 1, 0 };
    WaveView wave;
    std::unique_ptr<juce::FileChooser> chooser;

    template <typename Fn> void editInstrument (const juce::String& what, Fn&& fn);
    void setupRest();   // (the constructor's second half: RENAME, the numbers, LOOP, the waveform)
public:
    void showInstrumentMenu (int row);   // right-click: COPY, PASTE, DUPLICATE, CLEAR, RENAME, LOAD, PLAY
    // (Production Workflow items 22 + 54, POLAR proof - owner approval before final integration) each row's status: the tracks that
    // play it in the song (bright: in this block), a lamp lit while it sounds as heard, a ring when a note of it starts. The editor
    // feeds it (POLAR only); off, the list is as it was
    void setActivity (bool on, const prv::InstrumentUsage& usage, uint64_t sounding, uint64_t triggered);
    juce::String activityTooltip (int instrument) const;
private:
    bool actOn = false;
    prv::InstrumentUsage actUsage;
    uint64_t actSounding = 0, actTriggered = 0;
};

} // namespace prv::ui
