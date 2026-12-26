// Paula's Revenge - the TABLE page (v0.99): an instrument's TABLE, as on the M8 - 16 rows that step along
// with every note it plays. Each row: NOTE (semitones from the note played), VOL (00-40) and two commands
// (`>xy` loops back). SPEED: ticks a row. ON plays it with every note; `$xx` in the pattern picks one for a note.
// (Beta 3.1 Test Build 4, PG-023 / PF-027) two views: INSTRUMENT TABLE (as before) and TABLE BANK - 255 named,
// categorised tables the whole song shares, edited in the same 16-row editor and picked for one note by `&xx` -
// and a ? help panel (offline, scrollable; its text: docs/design/table-help/TABLE_HELP.txt, built in).
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "../PluginProcessor.h"

struct Ui2Test;   // (tools/gui_audit/ui2_test.cpp: the UI-2 acceptance tests)

namespace prv::ui
{
class CommandPicker;
class PresetBrowser;
class TablePage : public juce::Component
{
    friend struct ::Ui2Test;
public:
    explicit TablePage (PaulaProcessor&);
    ~TablePage() override;
    std::function<void()> onClose, onChanged;
    std::function<void (const juce::String&)> onStatus;

    void opened();
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    bool pol() const;            // (PW.7) the approved POLAR page
    void layoutPolar();
    void paintPolar (juce::Graphics&);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;

    // (also for tests) the cursor: row 0-15, column 0 NOTE, 1 VOL, 2 FX1, 3 FX2
    int  row = 0, col = 0;
    int  instrument() const;
    void setOn (bool on);
    void setNewCommands (bool on);            // (Test Build 6, D1) the song's NEW TABLE COMMANDS (undoable)
    void setSpeed (int ticks);                // 0 = a row a line
    void setNote (int r, int semis);          // kTableNoNote clears it
    void setVol (int r, int vol);             // kTableNoVol clears it
    void setFx (int r, int which, uint8_t cmd, uint8_t param, bool merge = true);   // (merge: typed digits are one undo step; the command window's picks are their own)
    void clearCell (int r, int c);
    void clearTable();
    void applyPreset (int i);                 // (Test Build 6, WP9) factory table i (tableFactoryPresets) into this table
    static juce::StringArray presetNames();
    // (Test Build 6, WP11) the preset browser: the 512 factory tables and yours. A bank slot that holds rows is replaced only
    // after REPLACE is pressed (never silently); a table using NEW TABLE COMMANDS in a song with that switch off says so
    void showPresets (bool show);
    bool presetsShowing() const;
    PresetBrowser* presetBrowser() const { return browser.get(); }   // (tests)
    void requestTablePreset (const InstrumentTable&, const juce::String& name, const juce::String& category, bool newCommands);
    void applyTablePreset (const InstrumentTable&, const juce::String& name, const juce::String& category, bool newCommands);
    void saveMyTablePreset (const juce::String& name);
    std::unique_ptr<PresetBrowser> browser;
    void fillBrowser();
    void play (bool on);
    bool typeKey (juce::juce_wchar ch);       // what a typed key does at the cursor (true: used)
    juce::Rectangle<float> cellRect (int r, int c) const;
    juce::String cellText (int r, int c) const;
    void showFxMenu (int r, int which);
    // (Test Build 6, WP1) a row's FX command picked with the pattern's own EFFECT COMMANDS window (CommandPicker), listing
    // the commands a table runs (tableCommandList): the same names, digits, keys and examples; CLEAR (DEL) takes it out
    std::unique_ptr<CommandPicker> picker;
    int  pickRow = 0, pickWhich = 0;
    void closeCommandMenu();

    // ---- (Test Build 4) the views. Switching never changes a TABLE ON, the song or what plays.
    bool bankView() const { return proc.editorState.tableBankView; }
    void setBankView (bool bank);
    int  bankSlot() const;                    // the bank slot in the editor, 0-254 (&01-&FF)
    void selectBankSlot (int slot);
    // the bank (each one undoable). A slot's number never changes by itself: ADD fills the first empty slot, DELETE
    // empties one in place, so &xx in the pattern keeps meaning the same table.
    int  addBankTable();                      // a new table in the first empty slot (-1: all 255 used)
    int  cloneBankTable();                    // the selected table into the first empty slot
    void renameBankTable (const juce::String& name);
    void setBankCategory (const juce::String& category);
    bool deleteBankTable();                   // empties the selected slot
    int  copyInstrumentToBank();              // this instrument's table into the first empty slot (named after it)
    void copyBankToInstrument();              // the selected bank table's SPEED and rows into this instrument's table (its ON kept)
    bool exportBankTable (const juce::File&) const;
    bool exportWholeBank (const juce::File&) const;
    bool importBankTable (const juce::File&, juce::String& error);                 // into the selected slot
    bool importWholeBank (const juce::File&, bool replaceAll, juce::String& error);
    void setSearch (const juce::String& text);
    void setCategoryFilter (const juce::String& category);   // "" = all
    const std::vector<int>& listedSlots() const { return listed; }
    bool showEmptySlots = false;              // the list shows all 255 slots (else the filled ones)
    bool listFocus = true;                    // bank view: the keys move in the list (false: in the table editor)
    juce::StringArray bankCategories() const; // the categories the bank uses, sorted

    // ---- (Test Build 4, PG-023) the ? help panel
    void showHelp (bool show);
    bool helpShowing() const;
    juce::String helpText() const;            // as shown: the built-in text with the registry's command lines filled in
    juce::Component* helpPanel() const;       // (tests)
    juce::Button& helpButton() { return helpBtn; }

private:
    PaulaProcessor& proc;
    PixButton instView { "INSTRUMENT TABLE", true }, bankViewBtn { "TABLE BANK", true }, helpBtn { "?" };
    PixButton insDown { "-" }, insUp { "+" }, onBtn { "ON", true }, speedDown { "-" }, speedUp { "+" };
    PixButton newCmdsBtn { "NEW COMMANDS", true };   // (Test Build 6, D1)
    PixButton presetBtn { "PRESETS..." }, copyBtn { "COPY" }, pasteBtn { "PASTE" }, clearBtn { "CLEAR" }, toBankBtn { "TO BANK" };
    PixButton playBtn { juce::String::charToString ((juce::juce_wchar) 1) + " HOLD TO PLAY" }, closeBtn { "CLOSE" };
    // the bank's controls
    PixButton addBtn { "ADD" }, editBtn { "EDIT" }, cloneBtn { "CLONE" }, renameBtn { "RENAME" }, catBtn { "CATEGORY" }, deleteBtn { "DELETE" };
    PixButton importBtn { "IMPORT..." }, exportBtn { "EXPORT..." }, toInstBtn { "TO INSTRUMENT" }, filterBtn { "SHOW: ALL" }, emptyBtn { "EMPTY SLOTS", true };
    juce::TextEditor search;
    std::unique_ptr<juce::TextEditor> nameBox;
    std::unique_ptr<juce::FileChooser> chooser;
    struct HelpPanel;
    std::unique_ptr<HelpPanel> help;
    juce::Rectangle<float> titleArea, insArea, speedArea, gridArea, helpArea, headArea, listArea, searchLabel, slotArea;
    juce::Rectangle<float> polarBox, polarList;   // (PW.7) the table's module and the bank's
    int  digit = 0;                // typing position in the cell (NOTE: tens/units; VOL: hi/lo; FX: command, hi, lo)
    bool negPending = false;       // NOTE: '-' typed before the number
    int  shownRow = -1;            // the row playing, as drawn
    InstrumentTable clip;          // COPY / PASTE (between instruments, bank tables, or one and the other)
    bool hasClip = false, clipFromBank = false;
    float gridPx = 0, gridRowH = 0;   // (set in resized: the grid's text size and row height, so all 16 rows fit)
    juce::String searchText, categoryFilter;
    std::vector<int> listed;       // the bank slots the list shows, in order
    int  listTop = 0;              // the first one drawn
    float textPx() const;
    float rowH() const;
    float listRowH() const;
    InstrumentTable& table();
    const InstrumentTable& table() const;
    template <typename Fn> void edit (const juce::String& what, Fn&& fn, bool merge = false);
    template <typename Fn> void editBank (int slot, const juce::String& what, Fn&& fn, bool merge = false);
    juce::String insName (int i) const;
    juce::String slotName (int slot) const;
    juce::String helpFor() const;   // (tests: the cell help on the right)
    int  playingRow() const;
    void moveCursor (int dr, int dc);
    void refilter();
    void layoutButtons();
    void showViewButtons();
    void moveInList (int by);
    void ensureSlotVisible();
    void chooseFile (bool save, const juce::String& title, const juce::String& pattern, std::function<void (const juce::File&)> then);
};
} // namespace prv::ui
