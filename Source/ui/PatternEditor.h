// Paula's Revenge - the pattern (block) editor
#pragma once
struct Ui2Test;   // (the UI-2 acceptance tests: tools/gui_audit/ui2_test.cpp)

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "CommandPicker.h"
#include "ChordPicker.h"
#include "Board.h"
#include <map>

namespace prv::ui
{
class PatternEditor : public juce::Component, public juce::TooltipClient   // (item 51: a header's whole name)
{
    friend class TrackBankBar;
    friend struct ::Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)
public:
    explicit PatternEditor (PaulaProcessor&);
    // a second editor with its own cursor, on one track of a block only (PHRASES: the phrase, written with
    // everything the pattern has - step, highlighting, copy / paste, transpose, the command list, undo)
    PatternEditor (PaulaProcessor&, PaulaProcessor::EditorState& ownState, int onlyTrack);
    void setOnlyTrack (int track);
private:
    PatternEditor (PaulaProcessor&, PaulaProcessor::EditorState&);   // (both public ones start here)
public:
    int  onlyTrackShown() const { return onlyTrack; }
    std::function<int()> playLineOverride;   // (one track: the line its owner says is playing, -1 = none)

    void paint (juce::Graphics&) override;
    void resized() override;
    // the view's own scrolling (FOLLOW doesn't scroll it while playing): ▲ / ▼ a page, ● to the play line
    void scrollView (int lines);
    void showPlayLine();
    int  playLineOffScreen() const;
    void showTracksFrom (int first);  // (Beta 3.1) that page of tracks, the cursor on the same place there
    // (POLAR, owner's requests 14 Dec 2026 21:09 / 22:46) every track of the song side by side, two ways: 16 CH beside the side
    // panels (the instruments in view; slim gutters and meters, the headers' numbers) and FULL at the window's width (the side
    // panels folded, as the mixer's ALL 16). Each track's note and instrument (its effect columns folded away - a dot where a
    // command is - so the text keeps a readable size); the cursor moves over the note and instrument columns. POLAR only, not BIG
    // VIEW; 1-8 / 9-16 as before
    enum AllMode { kAllOff = 0, kAll16Ch = 1, kAllFull = 2 };
    void setAllTracks (int mode);
    bool allTracksShown() const;      // 16 CH or FULL is what's shown (POLAR, more than 8 tracks, not BIG VIEW, not one track)
    bool fullTracksShown() const { return allTracksShown() && allMode == kAllFull; }
    bool tightTracks() const { return allTracksShown() && allMode == kAll16Ch; }   // (16 CH: beside the panels)
    // (Production Workflow item 22, POLAR) the tracks that play the selected instrument anywhere in the song (bit t = track t + 1):
    // their headers outlined in the accent colour. Returns true when it changed (the editor then repaints the banks)
    bool setInstrumentTracks (uint32_t tracks);
    uint32_t instrumentTracks() const { return instrTracks; }
    int  allTracksWanted() const { return allMode; }
    float rowHeightForTest() const { return rowH(); }        // (tools: the measured row height)
    float rowsAreaForTest() const { return rowsArea(); }     // (tools: the height the rows have)
    void showOtherHalf();
    void stepTracks (int dir);   // (PW.9) the page of tracks before (-1) / after (1)             // the next page of tracks: 5-8, 9-12... (BIG VIEW: 4 a page, else 8; the cursor goes to the same place there)
    void setTrackCount (int n);       // (v0.94) TRACKS: 1-16 (an undo step; a track taken away keeps its notes, hidden)
    void showTracksMenu();            // ADD A TRACK / TAKE ONE AWAY
    void fillEvery (int lines);       // (v0.95) FILL: the highlight's (or cursor's) first note every n lines
    void showFillMenu();              // FILL: every 1, 2, 3, 4, 8 or 16 lines; a command column's FADE / ALTERNATE (item 48)
    // (Production Workflow item 48) FILL an effect column (fx 0 = FX1, 1 = FX2) over the highlight (or from the cursor to the end
    // of the block): FADE from its first value to the last one with the same command, or ALTERNATE its first two values; on every
    // line or on the notes only. Each highlighted track on its own; one undo step. How many lines were written
    int  fillCommand (int fx, bool alternate, bool notesOnly);
    // (PW-WP3, item 48) the same, and RANDOM between the first and last values, shown in the pattern first: nothing is written, and the song
    // plays as it was, until APPLY (Enter; one undo step). R rolls again, Esc cancels. Once applied the values are ordinary, fixed ones
    enum class FillKind { Fade, Alternate, Random };
    bool previewFill (FillKind, int fx, bool notesOnly);
    bool rollFill();
    int  applyFill();                                  // how many lines were written
    void cancelFill (const juce::String& why = {});
    bool fillPreviewing() const { return fillShown != nullptr; }
    juce::String fillPreviewAt (int line, int track) const;   // (tests) "C2A", or ""
    const Board& fillBoard() const { return fillBar.board; }
    std::function<void()> onTracksChanged;   // playing: -1 = above the view, +1 = below, 0 = on it (or not playing)
    float viewTopLine() const { return viewTop; }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<void (int instrument, int pattern)> onOpenDrumLab;   // (item 34) a double-click on the note that plays a pattern
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMove (const juce::MouseEvent&) override;   // (item 51: which header the mouse is over)
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void focusLost (FocusChangeType) override;

    // called ~30x a second by the main editor
    bool followMoved = false;   // (E01) the change being told is FOLLOW's own: never a block picked to play next
    void tick();
    void visibilityChanged() override
    {
        if (isVisible()) return;
        if (picker != nullptr) picker->setVisible (false);
        if (chordPicker != nullptr) chordPicker->setVisible (false);
    }

    // right-click an effect cell: a list of the commands to pick from (also used by tests)
    void openCommandMenu (int line, int track, int group);   // group 1 = FX1, 2 = FX2
    bool isCommandMenuOpen() const { return picker != nullptr && picker->isVisible(); }
    CommandPicker* commandMenu() { return picker.get(); }
    void closeCommandMenu();

    // right-click a chord (0xy on a CHORD instrument's note line): the song's chord slots
    bool isChordCell (int line, int track, int group) const;
    void openChordMenu (int line, int track, int group);
    bool isChordMenuOpen() const { return chordPicker != nullptr && chordPicker->isVisible(); }
    ChordPicker* chordMenu() { return chordPicker.get(); }
    std::function<void (int slot)> onEditChords;     // EDIT CHORDS...: the CHORDS page on that slot

    // the track VU meters: one colour, chosen by right-clicking a meter (kept on this computer)
    std::function<void()> onVuMenu, onSpectrumMenu;
    std::function<void()> onClearBlock;   // (item 20: the block panel's CLEAR BLOCK..., asking first)
    std::function<bool (int note, bool on)> onInputNote;   // MIDI keyboard notes; true = taken (not recorded here)
    static juce::StringArray vuColourNames();
    static int  vuColourChoice();
    static void setVuColourChoice (int);
    juce::Colour vuColour (int track) const;
    bool isOnVu (juce::Point<float>) const;

    // the view: the line shown at the top (fractional while following playback)
    float getViewTop() const { return viewTop; }
    // (PF-004) the block in pages: FULL (1), HALF (2), QUARTER (4), EIGHTH (8); 0 = the usual scrolling view
    // (Beta 3) a track's own name, typed in its header (a double-click on the name)
    void renameTrack (int track);
    juce::Rectangle<int> trackNameRect (int slot) const;
    std::unique_ptr<juce::TextEditor> trackNameEdit;
    // (PG-018 / PG-019) MUTATOR and POLAR, normal view: the header's lower row (PAN's, before) shows the track's name
    bool nameRow() const;
    juce::Rectangle<float> nameRowRect (int slot) const;
    juce::Font polarNameFont (float width, const juce::String& name) const;   // (PW.7)
    void setBlockView (int divisions);
    std::function<void()> onViewChanged;   // (the window lays out again: FULL may take the spectrum's room)
    int  blockView() const { return onlyTrack >= 0 ? 0 : st.blockView; }
    int  pageLines() const;                 // lines to a page (0: not a paged view)
    int  pageCount() const;
    int  pageOf (int line) const;
    bool pagedView() const;                 // a paged view whose page fits on the screen (else it scrolls, as the usual view)
    void gotoPage (int page);               // the cursor to the same place on that page (LOOP PAGE: the loop goes there)
    static juce::String blockViewName (int divisions);
    juce::String pageText() const;          // (PW.19) "2 / 4 Â· 10-1F": the page shown and its lines, in hex as the line numbers are
    void stepPage (int d);                  // (PW.19) the page before / after: the BLOCK panel's keys, Page Up / Down, Alt+Shift+Left / Right
    // (PF-005) LOOP PAGE: block play loops the page shown; another page picked, the loop goes with it
    void setPageLoop (bool on);
    juce::Rectangle<float> scrollBarRect() const;   // (PF-004) at the right of the rows: where the view is in the block
    void paintOverChildren (juce::Graphics&) override;
    int   fullRows() const;      // whole rows that fit

    // actions also reachable from buttons
    void undo();
    void redo();
    void copyTrack (bool cut);
    void pasteTrack();
    void copyBlock (bool cut);
    void pasteBlock();
    void transposeTrack (int semis);
    void insertLine();
    void deleteLine();
    // (PG-011) Return (record = true): play with EDIT on / stop with EDIT off. Space (record = false): play / stop only
    void togglePlayStop (bool song, bool record = false, bool fromCursor = false);
    void stopPlayback();
    void toggleEdit();
    void doubleBlock();
    void halveBlock();

    // mouse selection of notes / effects (also used by tests). Columns count in
    // groups across the tracks: note+instrument, FX1, FX2 (when shown).
    bool hasSelection() const;
    bool cursorHasNote() const;      // (PW6-C02) the cell under the cursor has a note or an instrument number
    void highlightCursorCell();      // ... and it alone highlighted
    void letGoOfFollow();            // (PW6-C01)
    // BREAK TOOLS on the highlighted part (right-click it): 0 REVERSE, 1 STUTTER, 2 RATCHET, 3 RE-SEQUENCE SLICES
    juce::String breakTool (int tool);
    juce::String setCondition (uint8_t param);   // ?xy on the highlighted notes (0: take it off)
    // (Production Workflow item 27, option 1 - owner, 23 Dec 2026) TRIPLETS: the highlighted notes of one lane, in order, onto the triplet
    // points from the top of the highlight - three in `span` lines (4, 8 or 16) - each on its nearest line with an Mxx (xx/128 of a line,
    // late 01-7F / early 81-FF) in a free effect column. Notes with a timing of their own (Mxx, EDx, a slide) keep it and stay; one undo step.
    // Format-free (Mxx plays in earlier builds). The D7 lane with its own grid is a separate, outstanding requirement
    juce::String tripletsSelection (int span);
    // (Production Workflow item 24, option A) MUTE / UNMUTE: the highlighted notes (or the one under the cursor) muted - kept with their pitch,
    // playing nothing, nor their commands - or, when they are all muted, unmuted. One undo step
    juce::String muteNotes();
    // the highlighted lines and tracks (false = nothing highlighted)
    bool selectionArea (int& block, int& line0, int& line1, int& track0, int& track1) const;
    void selectRange (int line0, int line1, int track0, int group0, int track1, int group1);
    void clearSelection();
    void copySelection (bool cut);
    void pasteSelection();     // at the cursor line / track
    void deleteSelection();
    void selectAll();
    bool isMovingNotes() const { return moveDragging; }   // (tests)

    // marked loop (lines of the current block)
    void setLoopRange (int from, int to);   // also turns the loop on
    // (v1.01) the line loop moved on by its own length (dir +1: down to the next lines, -1: up), or made twice / half as
    // long from its start (Cmd+Alt+Down / Up / Right / Left)
    void moveLoop (int dir);
    void resizeLoop (bool twice);
    void setLoopOn (bool on);
    void syncLoop();                        // push the loop to the player
    std::function<void (const juce::String&)> onStatus;

    // notifies the main editor that cursor/block/edit/octave etc. changed
    std::function<void()> onStateChanged;

    void pushUndo (int blockIndex, const juce::String& what);
    void pushStructureUndo (const juce::String& what);   // before any change to block numbers / the sequence
    std::function<void (int)> onMoveSequence;   // Alt+Up/Down
    // the highlighted area: Cmd+B bounces it; a right-click inside it asks what to do
    std::function<void()> onBounce;
    std::function<void()> onResample;   // Shift+Cmd+B: RESAMPLE (chopped, in time)
    std::function<void (int line, int track, int group)> onSelectionMenu;
    // (Production Workflow items 23 + 49, PF-041) the INSTRUMENT LANE highlighted on its own (dragged, shift-clicked or Shift+Up / Down
    // in the instrument numbers): Up / Down step its instrument numbers, Delete clears them, copy / paste carry them alone, a right-click
    // asks what to do with them (CHANGE INSTRUMENT... first). With any highlight: CHANGE INSTRUMENT... / TRANSPOSE... and Cmd+Up / Down
    // transpose it (no highlight: the track, as before)
    std::function<void (int line, int track)> onInstrumentSelectionMenu;
    bool instrumentSelection() const { return hasSelection() && sel.instr; }
    void selectInstrumentRange (int line0, int line1, int track0, int track1);   // (tests too)
    int  setSelectedInstrument (int instrument);    // its notes (and numbers) take this instrument (index); how many changed
    int  stepSelectedInstrument (int delta);        // each number +/- delta (1 .. 63); how many changed
    int  transposeSelection (int semis);            // the highlighted notes; how many moved
    int  selectedInstrument() const;                // the one instrument the highlight has (index), -1 none or several
    // (PW.4 C10) every entry in the cursor's FX column, track and block with the same command as the one under the cursor, whatever its value
    // - highlighted, the lines between left out; how many (0: nothing under the cursor)
    int  selectMatchingCommands();
    void selectAllMatchingSaid();   // (the same, said on the status line - the command window's SELECT ALL MATCHING)
    bool partialSelection() const { return hasSelection() && ! sel.lineOn.empty(); }   // (tests)
    bool lineSelected (int l) const { return hasSelection() && l >= sel.l0 && l <= sel.l1 && selLine (l); }   // (tests)

private:
    PaulaProcessor& proc;
    PaulaProcessor::EditorState& st;
    int onlyTrack = -1;              // (>= 0: just this track - a phrase)
    int allMode = kAllOff;           // (POLAR: 16 CH or FULL chosen; shown when allTracksShown())
    float gutter() const;            // (modern) the room before a track's text: 14 units, 4 in 16 CH
    bool noteOnly() const;           // (16 CH on a window too narrow for note and instrument beside the panels: the note alone)
    int lastOverrideLine = -1;

    int panDragTrack = -1;
    int loopDragFrom = -1;              // dragging over the line numbers
    // (Production Workflow item 9) a track dragged by its name to another place: from, to (where it would go), and whether it moved
    // far enough to be a drag. Let go: PaulaProcessor::moveTrack (one undo step); Esc: cancelled
    int trackDragFrom = -1, trackDragTo = -1;
    bool trackDragging = false;
public:
    bool moveTrackTo (int from, int to);   // (the drag's and the menu's: says what happened; false if nothing moved)
    int  trackDragTarget() const { return trackDragging ? trackDragTo : -1; }   // (tests)
private:
    // (instr: the instrument lane alone. PW.4 C10, lineOn: a highlight that isn't every line - SELECT ALL MATCHING FX COMMANDS - one flag
    // per line from l0, empty for every line; what isn't marked is neither highlighted nor touched)
    struct Selection { int block = -1, l0 = 0, l1 = 0, c0 = 0, c1 = 0; bool instr = false; std::vector<uint8_t> lineOn; } sel;
    bool selLine (int l) const { return sel.lineOn.empty() || (l >= sel.l0 && l <= sel.l1 && sel.lineOn[(size_t) (l - sel.l0)] != 0); }
    int fxAnchor = -1;   // (PW.4 C09: where Shift+Up / Down started in FX1 / FX2)
    int  selGroup (int c) const { const int g = c % groupsPerTrack(); return sel.instr ? (g == 0 ? 3 : -1) : g; }   // (3: the number alone; -1: not in it)
    int  instrAnchor = -1;   // (Shift+Up / Down in the instrument numbers: where the marking started)
    uint32_t reseqCount = 0;   // c = track * groups + group
    struct ClipCell { int line, track, group; Cell cell; };
    struct SelClip { std::vector<ClipCell> cells; int lines = 0; bool instr = false; } selClip;
    enum class LastCopy { None, Track, Block, Selection } lastCopy = LastCopy::None;
    bool downInGrid = false, selDragging = false;
    // (v0.79) ALT+DRAG moves the highlighted notes (or the one clicked) to other lines / tracks; ALT+SHIFT+DRAG copies them
    bool moveDragging = false, moveCopy = false;
    int moveDL = 0, moveDT = 0;
    Selection moveFrom;
    void finishMove();
    int downLine = 0, downTrack = 0, downColumn = 0;
    int groupsPerTrack() const { return st.showFx2 ? 3 : 2; }
    static int groupOfColumn (int column) { return column <= 2 ? 0 : column <= 5 ? 1 : 2; }
public:
    bool cellAt (juce::Point<float>, int& line, int& track, int& column) const;   // (tests use it too)
private:
    template <typename Fn> void forEachSelected (Fn&& fn) const;   // fn (line, track, group)
    struct FillWrite { int line, track; uint8_t cmd, param; };
    // what a fill would write, worked out from the song as it is; kept: lines left alone because they hold another command
    struct FillPlan { std::vector<FillWrite> writes; std::vector<std::vector<uint8_t>> from; std::vector<int> pool; juce::String said, why; int tracks = 0, kept = 0; };
    FillPlan planFill (FillKind, int fx, bool notesOnly) const;
    int  writeFill (const FillPlan&, FillKind, int fx, bool notesOnly);
    void rollPlan (FillPlan&);
    struct FillShown { FillPlan plan; FillKind kind; int fx, block; bool notesOnly; uint64_t change; std::map<int, FillWrite> at; };
    std::unique_ptr<FillShown> fillShown;
    juce::Random fillRandom;
    struct FillBar : juce::Component { Board board { *this }; void paint (juce::Graphics& g) override { board.paint (g); } } fillBar;
    void placeFillBar();
    bool fillStillFits();
    juce::Rectangle<float> cornerRect() const;
    void askBlockNumber();
    int lineAtY (float y) const;
    juce::Rectangle<float> headerRect (int slot) const;
    juce::Rectangle<float> panRect (int slot) const;
    void setPanFromX (int track, float x);

    std::vector<prv::Cell> trackClip;
    int trackClipLines = 0;

    // scrolling: line 0 sits at the top; the view moves when the cursor nears an edge
    float viewTop = 0;
    bool scrollDragging = false;
    void scrollBarTo (float y);
    bool  viewFitsPage() const;
    float viewRowTarget() const;   // (a paged view) the height a row needs for a page to fill the rows' area
    int viewLine = -1, viewBlock = -1, viewFull = -1;
    bool wantMargin = true;            // keyboard moves keep a few lines of context; clicks don't
    void updateView (bool fromTick);
    float rowsArea() const;
    EdgeScroller edgeScroll;
    juce::Point<float> lastDragPos;
    juce::ModifierKeys lastDragMods;
    void applyDrag (juce::Point<float>);
    ScrollSteps wheel;
    std::unique_ptr<CommandPicker> picker;
    std::unique_ptr<ChordPicker> chordPicker;
    int pickLine = 0, pickTrack = 0, pickGroup = 1;
    // (PF-012) a command being edited in place: what the cell held (Esc puts it back), one undo step for the visit
    bool liveEditing = false; int liveBlock = 0; uint8_t liveCmd = 0, liveParam = 0;
    void applyLiveCommand (const CommandInfo&);
    void cancelLiveCommand();
    bool chordFromCommandList = false;   // (the chord list opened by picking # CHORD in the command list)
    void placePicker (juce::Component&);
    void applyPickedChord (int slot);
public:
    // what a command does on this cell: knob names for V / J, a plug-in instrument's knobs
    juce::String contextDescribe (int line, int track, uint8_t cmd, uint8_t param) const;
    int instrumentAt (int line, int track) const;   // the instrument playing there (-1 = none), looking up the track
private:
    juce::String contextName (int line, int track, uint8_t cmd) const;
    juce::String contextOverview (int line, int track, uint8_t cmd) const;
    bool ensureDubEcho();                 // (DUB THROW: SEND B set up as a dub echo, if it's still as it came)
    void applyPickedCommand (const CommandInfo&);

    std::map<int, int> heldKeys;   // key code -> jam note
    std::vector<int> pickerNotes;  // the chord list's audition, sounding
    // notes recorded and still held: their release writes OFF (plug-in / MIDI-out instruments)
    struct Held { int block = 0, line = 0, track = 0, instrument = 0, group = 0, serial = 0; };
    int noteSerial = 0;
    int trackSerial[kMaxTracks] {};                  // the newest recorded note on each track
    struct LastOff { int block = -1, line = -1; double ms = 0; };
    LastOff lastOff[kMaxTracks];                     // the OFF last written on each track
    std::map<int, Held> held;
    void noteRecorded (int note, int group = 0);
    // notes pressed together (kChordWindowMs) on a plug-in / MIDI-out instrument: when they match
    // the chord table they're rewritten as the root + #xy (DETECT CHORDS)
    struct ChordGroup
    {
        bool active = false;
        double firstMs = 0;
        int instrument = 0, id = 0;
        int block = 0, line = 0, track = 0;                      // the cursor before the first note
        std::vector<int> notes;
        struct Touched { int line, track; Cell before; };
        std::vector<Touched> touched;                            // cells written, in order
    } chordGroup;
    int nextGroupId = 1;
    void applyChordGroup();
public:
    // a PAD: plays the current instrument at C of the octave (EDIT on: written, as a key would be)
    void padDown();
    void padUp();
    void recordNote (int note, double timeMs, const Player::PlayPos* at = nullptr);   // a played note, EDIT on (tests call it too); at: where playback was
    void recordRelease (int note, const Player::PlayPos& pos);   // (tests call it too)
    static bool detectChords();                                  // DETECT CHORDS (prefs, on by default)
    static bool followInstrument();                              // AUTO INST: a click on a note picks its instrument (prefs, off - D13); off: only its number
    // (Production Workflow item 37, PG-038, POLAR) while EDIT is on, the track being recorded has a red outline round its header and
    // column - flashing (pref "recordFlash", on unless turned off) or steady. Apart from the cursor (cyan), MUTE and SOLO
    // (Production Workflow item 51, PG-042, POLAR) 16 CH: a track's own name that doesn't fit - the selected or hovered track's scrolls
    // (a pause, slowly to its end, a pause, back to its start), the others show their start cut with ".."; the header's tooltip
    // has the whole name. What a header's name row shows, and how far it has scrolled (tests and paint share it)
    struct ShownName { juce::String text; float offset = 0; bool scrolling = false, cut = false; };
    ShownName shownTrackName (int slot, double nowSeconds) const;
    juce::String getTooltip() override;
    int hoveredHeaderTrack() const { return hoverHeaderTrack; }
    static bool recordFlash();
    static void setRecordFlash (bool on);
    juce::Rectangle<float> recordOutlineRect() const;            // (empty: none shown - EDIT off, another skin, the track not in view)
    float recordOutlineAlpha() const;                            // (its strength now: 1 steady; 0.4..1 flashing)
    static void setFollowInstrument (bool);
    int  followInstrumentAt (int line, int track) const;         // what a click there picks: the cell's instrument (its own, else the last above); -1 = an empty cell
    int  numberInstrumentAt (int line, int track) const;         // (AUTO INST off) the instrument number written in the cell; -1 = none
    std::function<void (int instrument)> onFollowInstrument;
    juce::Point<float> cellCentre (int line, int track, int column) const   // (tests) where a cell is drawn now
    {
        const float px = fontPx();
        return { colX (track - firstTrack(), column) + px * PixelFont::kCellW * 0.5f, headerH() + ((float) line - (float) viewTop + 0.5f) * rowH() };
    }
    static bool recordNoteOffs();                                // NOTE-OFFS: recording writes OFFs at all (prefs, on)
    static void setRecordNoteOffs (bool);
    static void setDetectChords (bool);
    static int  gridLines();                                     // GRID: a highlighted line every 2, 4, 8 or 16 (prefs, 4)
    static void setGridLines (int lines);
    static int  captureQuantise();                               // CAPTURE QUANTISE: 0 = as played (Mxx), 1/2/4/8 = every Nth line (prefs, 1)
    static void setCaptureQuantise (int lines);
private:
    float vu[prv::kMaxTracks] {};
    int64_t meterClock = 0;   // (stages 10 / 11: the shared meters' clock last shown)
    // LIVE FEEDBACK: each track's scope (under its header) and a flash on each new note
    float flash[prv::kMaxTracks] {};
    int   notesSeen[prv::kMaxTracks] {};
    bool  scopeLive = false;                       // (something on a scope: redraw the header each frame)
    float tabH() const;                            // the name / pan part of the header
    // (UI-2) MUTATOR / POLAR on the main window: the approved layout (UI-1) - the same cells, keys and mouse actions
public:
    bool  isModern() const;
    bool  scopesShown() const;                     // the scopes: their own setting in the modern layout (off at first)
    juce::Rectangle<float> soloRect (int slot) const;   // (modern) the S key in a track's header
    juce::Rectangle<float> muteRect (int slot) const;   // (modern) the M key
    juce::Rectangle<float> pageReadout() const;         // (modern) "1-4 / 8" under BLK: a click shows the next page
private:
    float trackLeft (int slot) const;              // where a track's column starts (its divider)
    int   slotAt (float x) const;
    float scopeH() const;                          // the scopes under it (0 when off)
    void  paintScope (juce::Graphics&, juce::Rectangle<float>, int track);
    void  paintModernHeader (juce::Graphics&);
public:
    juce::Rectangle<float> scopeRect (int slot) const;   // (tests use it too)
    float flashOf (int track) const { return flash[track]; }
    int   headerRepaints = 0;
private:
    int lastDrawnLine = -1, lastDrawnBlock = -1;
    int lastPlayLine = -1, lastPlayBlock = -1;   // (the play-line marker as last drawn)
public:
    int repaintsAsked = 0;                       // (tests)
private:

    // geometry
    int pageTracks() const;           // tracks a page: 4 (BIG VIEW) or 8, in every skin (PF-008)
    int visibleTracks() const;
    int trackChars() const;
    int numColumns() const;
    float helpHeight() const;
    float helpReserve() const;   // (Beta 3.1) the room kept for it: always, in a block view
    int firstTrack() const;
    uint32_t instrTracks = 0;   // (item 22)
    juce::Rectangle<float> lastRecordOutline;   // (item 37)
    int hoverHeaderTrack = -1;                  // (item 51) the track whose header the mouse is over (-1: none)
    mutable bool marqueeShown = false;          // (item 51) a name scrolled in the last paint: the header is redrawn while it does
    int recordFlashTick = 0;
    float fontPx() const;
    void placeArrows();
    float arrowsW() const;            // the ▲ ● ▼ column at the right
    // BIG VIEW: the tab after the 4 tracks shown, to the other 4 ("TRACKS 5-8 >" / "< TRACKS 1-4")
    bool  halfTabShown() const { return onlyTrack < 0 && ! isModern() && visibleTracks() < proc.song.numTracks; }
    float halfTabMinW() const { return halfTabShown() ? Theme::px * (PixelFont::kCellW + 4) : 0.0f; }   // one character wide
    float halfTabW() const;           // what's left beside the tracks (at least one character wide)
    PixButton halfBtn { "TRACKS\n5-8\n\x01" };
    PixButton addTrackBtn { "+" };    // (v0.94) a track more
    PixButton viewUpBtn { juce::String::charToString ((juce::juce_wchar) 3) }, viewPlayBtn { juce::String::charToString ((juce::juce_wchar) 5) },
              viewDownBtn { juce::String::charToString ((juce::juce_wchar) 4) };
    int viewRepeat = 0;
    float rowH() const;
    float headerH() const;
    float trackW() const;
    float lineNumW() const;
    float colX (int trackSlot, int column) const;
    float charX (int trackSlot, int group, int character) const;   // (PW.19) the left of a character's place: dots, letters, digits, cursor and mouse alike
    // (PW.7) POLAR's approved tracker: each track's note, instrument, FX and FX2 in a column of its own, spread over the track's width
    bool  polarCells() const;
    int   cellGroups() const { return allTracksShown() ? (noteOnly() ? 1 : 2) : st.showFx2 ? 4 : 3; }
    juce::Rectangle<float> cellArea (int trackSlot, int group) const;   // group 0 note, 1 instrument, 2 FX, 3 FX2 (x and width only)
    float rowHeadW() const;                                             // the line numbers' column
    void  paintPolarHeader (juce::Graphics&);
    int   colChars (int column) const;

    int  noteForKey (const juce::KeyPress&) const;
    void moveLine (int delta);
    void moveColumn (int delta);
    void moveTrack (int delta);
    void advance();
    void enterNote (int note);
    int padHeld = -1;   // (the note a held pad is playing)
    void enterHex (int value);
    void clearField();
    void changed();
    int  blockLines() const;
};

// (Beta 3.1) TRACK BANKS: a bar over the pattern when the song has more tracks than a page shows - a key for each page,
// the one shown lit. Normal view: TRACKS 1-8 / 9-16. BIG VIEW: 1-4, 5-8, 9-12, 13-16. In every skin. (The modern skins had
// only a small "1-8 / 16" under the block number, which gave no sign it could be clicked.)
class TrackBankBar : public juce::Component
{
public:
    TrackBankBar (PaulaProcessor& p, PatternEditor& pe) : proc (p), pat (pe) { setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
    bool wanted() const;                       // more tracks than a page
    bool inlineRow = false;                    // (POLAR Design A R2) in the transport row: no name, no row of its own, the banks share its width
    int  banks() const;
    juce::Rectangle<float> bankRect (int i) const;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    PaulaProcessor& proc;
    PatternEditor& pat;
};
} // namespace prv::ui
