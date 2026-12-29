// Paula's Revenge - the TABLE page (see TablePage.h)
#include "../project/StorageLocations.h"
#include "TablePage.h"
#include "modern/PolarPage.h"
#include "ChoiceBox.h"
#include "CommandPicker.h"
#include "../engine/Commands.h"
#include "../engine/SongOps.h"
#include "../TableBankFile.h"
#include "InlineEdit.h"
#include "PresetBrowser.h"
#include "TablePresets.h"
#include "../engine/FactoryTables.h"
#include <BinaryData.h>

namespace prv::ui
{
namespace
{
    juce::String hx (int v, int digits = 2) { return juce::String::toHexString (v).toUpperCase().paddedLeft ('0', digits); }

    // (Test Build 6, WP1) the commands a table row runs, their names and meanings: the registry's (Commands.h tableSupports,
    // tableCommandList, describeTableCommand) - one list for typing, the menu, the cell help and the ? help
    // (Test Build 6, D1) v2: the song's NEW TABLE COMMANDS
    juce::String tableMeaning (uint8_t c, uint8_t p, bool v2) { return juce::String (describeTableCommand (c, p, v2)); }
    // the value a command's character puts in (the table's own starting values, as before; E gives E90, as the help says)
    uint8_t tableStartValue (int cmd, bool v2)
    {
        if (cmd == 0xE) return 0x90;
        for (const auto& t : tableCommandList (v2)) if (t.cmd == cmd) return t.param;
        return 0;
    }

}

// ---------------------------------------------------------------- (Test Build 4) the ? help panel
// The text is docs/design/table-help/TABLE_HELP.txt, built in (no network). Two lines in it are filled from the command
// registry when shown, so the help can't drift from what a table accepts: {{TABLE_COMMANDS}} and {{BANK_COMMAND}}.
struct TablePage::HelpPanel : public juce::Component
{
    struct Line { juce::String text; float px = 1; bool heading = false; float y = 0, h = 0; };
    struct Content : public juce::Component
    {
        std::vector<Line> lines;
        juce::Colour ink, head;
        void paint (juce::Graphics& g) override
        {
            const auto clip = g.getClipBounds().toFloat();
            for (const auto& l : lines)
            {
                if (l.y + l.h < clip.getY() || l.y > clip.getBottom() || l.text.isEmpty()) continue;
                PixelFont::drawLeft (g, l.text, { 0.0f, l.y, (float) getWidth(), l.h }, l.px, l.heading ? head : ink);
            }
        }
    };
    PixButton closeBtn { "CLOSE HELP (ESC)" };
    juce::Viewport view;
    Content content;
    juce::String text;
    std::function<void()> onClose;
    std::vector<std::pair<int, float>> sections;   // section number, its y

    HelpPanel()
    {
        closeBtn.setTitle ("Close TABLE help");
        closeBtn.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible (closeBtn);
        view.setViewedComponent (&content, false);
        view.setScrollBarsShown (true, false);
        view.setScrollBarThickness ((int) (Theme::px * 5));
        addAndMakeVisible (view);
        setWantsKeyboardFocus (true);
        setTitle ("TABLE help");
        setDescription ("How tables, the TABLE BANK and their commands work");
        setAccessible (true);
    }
    static bool isSectionTitle (const juce::String& t) { return t.length() > 3 && juce::CharacterFunctions::isDigit (t[0]) && t[1] == '.' && t[2] == ' '; }
    static bool isSubHeading (const juce::String& t)
    {
        return t.isNotEmpty() && t == t.toUpperCase() && t.endsWithChar (':') && ! t.startsWithChar (' ') && ! t.startsWithChar ('-') && t.length() < 60;
    }
    void layoutText()
    {
        const float px = Theme::px, body = px * 1.25f, big = px * 1.75f;
        const float w = (float) std::max (100, view.getMaximumVisibleWidth() - (int) (px * 4));
        content.lines.clear(); sections.clear();
        float y = px * 2;
        auto add = [&] (const juce::String& s, float p, bool heading)
        {
            const float h = PixelFont::textHeight (p) + p * 3;
            content.lines.push_back ({ s, p, heading, y, h });
            y += h;
        };
        for (auto raw : juce::StringArray::fromLines (text))
        {
            raw = raw.trimEnd();
            if (raw.startsWith ("=====")) continue;
            if (raw.isEmpty()) { y += body * 5; continue; }
            const bool title = isSectionTitle (raw) || raw.startsWith ("TABLE HELP");
            const bool sub = ! title && isSubHeading (raw);
            const float p = title ? big : body;
            if (title) { y += body * 4; if (isSectionTitle (raw)) sections.emplace_back (raw.getIntValue(), y); }
            // wrapped to the width; a list item's or an example's later lines keep its indent
            int indent = 0;
            while (indent < raw.length() && raw[indent] == ' ') ++indent;
            if (raw.substring (indent).startsWith ("- ")) indent += 2;
            if (PixelFont::labelWidth (raw, p) <= w) { add (raw, p, title || sub); continue; }   // (fits: kept exactly, columns and all)
            const juce::String pad = juce::String::repeatedString (" ", indent);
            int lead = 0;
            while (lead < raw.length() && raw[lead] == ' ') ++lead;
            juce::String lineText = raw.substring (0, lead);
            for (const auto& word : juce::StringArray::fromTokens (raw.substring (lead), " ", ""))
            {
                if (word.isEmpty()) continue;
                const auto trial = lineText.trim().isEmpty() ? lineText + word : lineText + " " + word;
                if (lineText.trim().isNotEmpty() && PixelFont::labelWidth (trial, p) > w)   // (drawn as a label: its own width, not the pixel cells')
                {
                    add (lineText, p, title || sub);
                    lineText = pad + word;
                }
                else lineText = trial;
            }
            if (lineText.isNotEmpty()) add (lineText, p, title || sub);
        }
        content.setSize ((int) w, (int) (y + px * 8));
    }
    void scrollToSection (int n)
    {
        for (const auto& s : sections) if (s.first == n) { view.setViewPosition (0, (int) std::max (0.0f, s.second - Theme::px * 4)); return; }
        view.setViewPosition (0, 0);
    }
    void paint (juce::Graphics& g) override
    {
        const auto& pal = Theme::palFor (*this);
        g.fillAll (pal.panel);
        g.setColour (PixelFont::polar ? pc (0xff39707e) : Theme::skin.hot);
        g.drawRect (getLocalBounds().toFloat(), std::max (1.0f, Theme::px * 0.75f));
        PixelFont::drawLeft (g, "TABLE HELP", juce::Rectangle<float> (Theme::px * 4, Theme::px * 3, (float) getWidth(), PixelFont::textHeight (Theme::px * 1.75f) + Theme::px * 4), Theme::px * 1.75f, pal.ink);
    }
    void resized() override
    {
        const float px = Theme::px;
        auto r = getLocalBounds().reduced ((int) (px * 3));
        auto top = r.removeFromTop ((int) (px * 13));
        closeBtn.setBounds (top.removeFromRight ((int) (px * 6 * 17 + px * 4)));
        r.removeFromTop ((int) (px * 2));
        view.setBounds (r);
        content.ink = Theme::palFor (*this).ink;
        content.head = PixelFont::polar ? pc (0xff6ad4f5) : Theme::skin.hot;
        layoutText();
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        const auto code = k.getKeyCode();
        const int step = (int) (Theme::px * 14), page = std::max (step, view.getHeight() - step);
        auto by = [this] (int d) { view.setViewPosition (0, juce::jlimit (0, std::max (0, content.getHeight() - view.getHeight()), view.getViewPositionY() + d)); };
        if (code == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
        if (code == juce::KeyPress::upKey) { by (-step); return true; }
        if (code == juce::KeyPress::downKey) { by (step); return true; }
        if (code == juce::KeyPress::pageUpKey) { by (-page); return true; }
        if (code == juce::KeyPress::pageDownKey || code == juce::KeyPress::spaceKey) { by (page); return true; }
        if (code == juce::KeyPress::homeKey) { view.setViewPosition (0, 0); return true; }
        if (code == juce::KeyPress::endKey) { by (content.getHeight()); return true; }
        // (PB-010) a key the help doesn't use stops here - except the window's own shortcuts (Cmd+...)
        return ! k.getModifiers().isCommandDown();
    }
};

// ---------------------------------------------------------------- the page
TablePage::TablePage (PaulaProcessor& p) : proc (p)
{
    auto& st = proc.editorState;
    auto changed = [this] { play (false); row = 0; col = 0; digit = 0; repaint(); if (onChanged) onChanged(); };
    insDown.onClick = [&st, changed] { st.instrument = (st.instrument + kMaxInstruments - 1) % kMaxInstruments; changed(); };
    insUp.onClick   = [&st, changed] { st.instrument = (st.instrument + 1) % kMaxInstruments; changed(); };
    onBtn.setClickingTogglesState (false);
    onBtn.onClick = [this] { setOn (! table().on); };
    newCmdsBtn.setClickingTogglesState (false);
    newCmdsBtn.onClick = [this] { setNewCommands (! proc.song.tableCommands2); };
    speedDown.onClick = [this] { setSpeed (table().speed - 1); };
    speedUp.onClick = [this] { setSpeed (table().speed + 1); };
    presetBtn.onClick = [this] { showPresets (! presetsShowing()); };
    copyBtn.onClick = [this]
    {
        clip = table(); hasClip = true; clipFromBank = bankView();
        if (onStatus) onStatus (bankView() ? "BANK TABLE " + hx (bankSlot() + 1) + " COPIED - PASTE IT INTO ANOTHER BANK SLOT OR AN INSTRUMENT'S TABLE"
                                           : juce::String ("TABLE COPIED - PICK ANOTHER INSTRUMENT, OR THE TABLE BANK, AND PASTE"));
    };
    pasteBtn.onClick = [this]
    {
        if (! hasClip) { if (onStatus) onStatus ("NOTHING COPIED YET - COPY A TABLE FIRST"); return; }
        const auto c = clip;
        const bool keepOn = bankView() || clipFromBank;   // (a bank table has no ON of its own: an instrument's stays as it is)
        edit ("PASTE TABLE", [c, keepOn] (InstrumentTable& t) { const bool on = t.on; t = c; if (keepOn) t.on = on; });
        if (onStatus) onStatus ("TABLE PASTED INTO " + (bankView() ? "BANK SLOT " + hx (bankSlot() + 1) : insName (instrument())));
    };
    clearBtn.onClick = [this] { clearTable(); };
    toBankBtn.onClick = [this] { copyInstrumentToBank(); };
    playBtn.onStateChange = [this] { play (playBtn.isDown()); };
    closeBtn.onClick = [this] { play (false); if (onClose) onClose(); };
    instView.setClickingTogglesState (false);
    bankViewBtn.setClickingTogglesState (false);
    instView.onClick = [this] { setBankView (false); };
    bankViewBtn.onClick = [this] { setBankView (true); };
    helpBtn.setTooltip ("TABLE HELP: HOW TABLES, THE TABLE BANK AND THEIR COMMANDS WORK (ESC CLOSES IT)");
    helpBtn.setTitle ("TABLE help");
    helpBtn.setDescription ("Opens the TABLE help panel");
    helpBtn.onClick = [this] { showHelp (! helpShowing()); };
    // the bank
    addBtn.onClick = [this] { addBankTable(); };
    editBtn.onClick = [this] { listFocus = false; grabKeyboardFocus(); repaint(); if (onStatus) onStatus ("EDITING BANK TABLE " + slotName (bankSlot()) + " - ESC GOES BACK TO THE LIST"); };
    cloneBtn.onClick = [this] { cloneBankTable(); };
    renameBtn.onClick = [this]
    {
        const auto& b = proc.song.tableBank[(size_t) bankSlot()];
        if (! b.present()) { if (onStatus) onStatus ("SLOT " + hx (bankSlot() + 1) + " IS EMPTY - ADD A TABLE, OR TYPE INTO THIS ONE, FIRST"); return; }
        openInlineEdit (nameBox, *this, slotArea.toNearestInt(), juce::String (b.name), kBankNameMax,
                        [this] (const juce::String& t) { renameBankTable (t); nameBox.reset(); grabKeyboardFocus(); });
    };
    catBtn.onClick = [this]
    {
        if (! proc.song.tableBank[(size_t) bankSlot()].present()) { if (onStatus) onStatus ("SLOT " + hx (bankSlot() + 1) + " IS EMPTY"); return; }
        std::vector<MenuItem> items;
        for (const auto& c : bankCategories()) items.push_back ({ c, [this, c] { setBankCategory (c); } });
        items.push_back ({ "NEW CATEGORY...", [this]
        {
            openInlineEdit (nameBox, *this, slotArea.toNearestInt(), juce::String (proc.song.tableBank[(size_t) bankSlot()].category), kBankCategoryMax,
                            [this] (const juce::String& t) { setBankCategory (t); nameBox.reset(); grabKeyboardFocus(); });
        } });
        items.push_back ({ "NO CATEGORY", [this] { setBankCategory ({}); } });
        showMenu ("CATEGORY FOR BANK TABLE " + hx (bankSlot() + 1), std::move (items));
    };
    deleteBtn.onClick = [this]
    {
        const int s = bankSlot();
        if (! proc.song.tableBank[(size_t) s].present()) { if (onStatus) onStatus ("SLOT " + hx (s + 1) + " IS ALREADY EMPTY"); return; }
        const int uses = bankUses (proc.song, s);
        showMenu ("DELETE BANK TABLE " + slotName (s) + "?" + (uses > 0 ? " " + juce::String (uses) + " NOTE" + (uses == 1 ? "" : "S") + " USE &" + hx (s + 1) + " AND WILL PLAY WITHOUT IT" : juce::String()),
                  { { "DELETE IT (UNDO BRINGS IT BACK)", [this] { deleteBankTable(); } }, { "KEEP IT", [] {} } });
    };
    importBtn.onClick = [this]
    {
        std::vector<MenuItem> items;
        items.push_back ({ "A TABLE INTO SLOT " + hx (bankSlot() + 1) + " (REPLACES IT)...", [this]
        {
            chooseFile (false, "IMPORT A TABLE", juce::String ("*") + tablefile::kTableExt + ";*" + tablefile::kBankExt, [this] (const juce::File& f)
            {
                juce::String err;
                if (! importBankTable (f, err) && onStatus) onStatus ("IMPORT: " + err);
            });
        } });
        for (const bool replace : { false, true })
            items.push_back ({ replace ? juce::String ("A WHOLE BANK - REPLACE THIS SONG'S BANK...") : juce::String ("A WHOLE BANK - ADD TO THIS SONG'S BANK (FILLED SLOTS KEPT)..."), [this, replace]
            {
                chooseFile (false, "IMPORT A TABLE BANK", juce::String ("*") + tablefile::kBankExt + ";*" + tablefile::kTableExt, [this, replace] (const juce::File& f)
                {
                    juce::String err;
                    if (! importWholeBank (f, replace, err) && onStatus) onStatus ("IMPORT: " + err);
                });
            } });
        showMenu ("IMPORT", std::move (items));
    };
    exportBtn.onClick = [this]
    {
        std::vector<MenuItem> items;
        items.push_back ({ "THIS TABLE (" + slotName (bankSlot()) + ")...", [this]
        {
            if (! proc.song.tableBank[(size_t) bankSlot()].present()) { if (onStatus) onStatus ("SLOT " + hx (bankSlot() + 1) + " IS EMPTY - NOTHING TO EXPORT"); return; }
            const auto nm = juce::File::createLegalFileName (juce::String (proc.song.tableBank[(size_t) bankSlot()].name).trim());
            chooseFile (true, "EXPORT A TABLE", juce::String ("*") + tablefile::kTableExt, [this] (const juce::File& f)
            {
                const bool ok = exportBankTable (f.withFileExtension (tablefile::kTableExt));
                if (onStatus) onStatus (ok ? "EXPORTED " + f.getFileName().toUpperCase() : juce::String ("EXPORT FAILED - THE FILE COULDN'T BE WRITTEN"));
            });
            juce::ignoreUnused (nm);
        } });
        items.push_back ({ "THE WHOLE BANK...", [this]
        {
            chooseFile (true, "EXPORT THE TABLE BANK", juce::String ("*") + tablefile::kBankExt, [this] (const juce::File& f)
            {
                const bool ok = exportWholeBank (f.withFileExtension (tablefile::kBankExt));
                if (onStatus) onStatus (ok ? "EXPORTED THE BANK TO " + f.getFileName().toUpperCase() : juce::String ("EXPORT FAILED - THE FILE COULDN'T BE WRITTEN"));
            });
        } });
        showMenu ("EXPORT", std::move (items));
    };
    toInstBtn.onClick = [this] { copyBankToInstrument(); };
    filterBtn.onClick = [this]
    {
        std::vector<MenuItem> items;
        items.push_back ({ "ALL CATEGORIES", [this] { setCategoryFilter ({}); } });
        for (const auto& c : bankCategories()) items.push_back ({ c, [this, c] { setCategoryFilter (c); } });
        showMenu ("SHOW", std::move (items));
    };
    emptyBtn.setClickingTogglesState (false);
    emptyBtn.onClick = [this] { showEmptySlots = ! showEmptySlots; refilter(); repaint(); };
    search.setTextToShowWhenEmpty ("SEARCH NAME, CATEGORY OR NUMBER", Theme::skin.dim);
    search.setTitle ("Search the TABLE BANK");
    search.onTextChange = [this] { setSearch (search.getText()); };
    search.onReturnKey = [this] { listFocus = true; grabKeyboardFocus(); repaint(); };
    search.onEscapeKey = [this] { listFocus = true; grabKeyboardFocus(); repaint(); };
    for (auto* b : { &instView, &bankViewBtn, &helpBtn, &insDown, &insUp, &onBtn, &speedDown, &speedUp, &presetBtn, &copyBtn, &pasteBtn, &clearBtn, &newCmdsBtn,
                     &toBankBtn, &playBtn, &closeBtn, &addBtn, &editBtn, &cloneBtn, &renameBtn, &catBtn, &deleteBtn, &importBtn, &exportBtn,
                     &toInstBtn, &filterBtn, &emptyBtn })
        addAndMakeVisible (b);
    addAndMakeVisible (search);
    setWantsKeyboardFocus (true);
    refilter();
    showViewButtons();
}

TablePage::~TablePage() { play (false); }

int TablePage::instrument() const { return juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument); }
int TablePage::bankSlot() const { return juce::jlimit (0, kBankSlots - 1, proc.editorState.bankSlot); }
InstrumentTable& TablePage::table() { return bankView() ? proc.song.tableBank[(size_t) bankSlot()].table : proc.song.instruments[(size_t) instrument()].table; }
const InstrumentTable& TablePage::table() const { return bankView() ? proc.song.tableBank[(size_t) bankSlot()].table : proc.song.instruments[(size_t) instrument()].table; }

juce::String TablePage::insName (int i) const
{
    const auto& in = proc.song.instruments[(size_t) i];
    return hx (i + 1) + " " + (in.name.empty() ? juce::String (in.hasData() ? "(NO NAME)" : "(EMPTY)") : juce::String (in.name).toUpperCase());
}

juce::String TablePage::slotName (int s) const
{
    const auto& b = proc.song.tableBank[(size_t) juce::jlimit (0, kBankSlots - 1, s)];
    return hx (s + 1) + " " + (b.name.empty() ? juce::String (b.present() ? "(NO NAME)" : "(EMPTY)") : juce::String (b.name).toUpperCase());
}

template <typename Fn> void TablePage::edit (const juce::String& what, Fn&& fn, bool merge)
{
    if (bankView())
    {
        editBank (bankSlot(), what, [&fn] (InstrumentTable& t) { fn (t); t.on = false; }, merge);   // (a bank table's ON is never used)
        return;
    }
    proc.history.instrument (instrument(), what, merge);
    proc.withLock ([&] { fn (table()); });
    repaint();
    if (onChanged) onChanged();
}

// (Test Build 4) a bank slot's rows and SPEED change under the lock (no allocation there); its name and category are never
// read by the audio thread, so they are changed outside it
template <typename Fn> void TablePage::editBank (int slot, const juce::String& what, Fn&& fn, bool merge)
{
    if (slot < 0 || slot >= kBankSlots) return;
    proc.history.bank (slot, what, merge);
    proc.withLock ([&] { fn (proc.song.tableBank[(size_t) slot].table); });
    refilter();
    repaint();
    if (onChanged) onChanged();
}

void TablePage::opened()
{
    row = juce::jlimit (0, kTableRows - 1, row);
    digit = 0; negPending = false;
    refilter();
    showViewButtons();
    resized();
    grabKeyboardFocus();
    if (onStatus)
    {
        if (bankView())
            onStatus ("TABLE BANK: 255 TABLES THE WHOLE SONG SHARES - &XX IN THE PATTERN PLAYS ONE WITH A NOTE. ? EXPLAINS");
        else
            onStatus (table().used() ? juce::String ("TABLE: TYPE IN THE ROWS - HOLD TO PLAY HEARS IT; ON PLAYS IT WITH EVERY NOTE")
                                     : juce::String ("TABLE: EMPTY - TYPE A NOTE (+7, -12) OR A COMMAND, OR PICK ONE FROM PRESETS..."));
    }
    repaint();
}

void TablePage::setBankView (bool bank)
{
    if (bank == bankView()) return;
    play (false);   // (only the page's own preview: the song plays on)
    proc.editorState.tableBankView = bank;
    row = 0; col = 0; digit = 0; negPending = false;
    listFocus = true;
    refilter();
    showViewButtons();
    resized();
    grabKeyboardFocus();
    if (help != nullptr && help->isVisible()) help->scrollToSection (bank ? 5 : 1);
    repaint();
    if (onStatus) onStatus (bank ? juce::String ("TABLE BANK - PICK A TABLE ON THE LEFT, ADD ONE, OR TAB TO EDIT THE ONE PICKED")
                                 : "INSTRUMENT TABLE: " + insName (instrument()));
}

void TablePage::showViewButtons()
{
    const bool b = bankView();
    instView.setToggleState (! b, juce::dontSendNotification);
    bankViewBtn.setToggleState (b, juce::dontSendNotification);
    instView.onAccent = ! b ? Theme::skin.accentSel : juce::Colours::transparentBlack;
    bankViewBtn.onAccent = b ? Theme::skin.accentSel : juce::Colours::transparentBlack;
    onBtn.setVisible (! b);
    toBankBtn.setVisible (! b);
    for (auto* c : std::initializer_list<juce::Component*> { &addBtn, &editBtn, &cloneBtn, &renameBtn, &catBtn, &deleteBtn, &importBtn, &exportBtn, &toInstBtn, &filterBtn, &emptyBtn, &search })
        c->setVisible (b);
    emptyBtn.setToggleState (showEmptySlots, juce::dontSendNotification);
    filterBtn.setButtonText (categoryFilter.isEmpty() ? juce::String ("SHOW: ALL") : "SHOW: " + categoryFilter.toUpperCase());
}

int TablePage::playingRow() const
{
    // the page's own note, else a track playing this table
    // (NEW-032) from what the player published at the end of its last block - never the voices themselves (the audio thread's)
    const int src = bankView() ? kTableSourceBank + bankSlot() : instrument();
    const int pr = proc.player.uiPreviewTableRow();
    if (pr >= 0 && proc.player.uiPreviewTableSource() == src) return pr;
    for (int t = 0; t < kMaxTracks; ++t)
        if (proc.player.uiTableSource (t) == src) return proc.player.uiTableRow (t);
    return -1;
}

void TablePage::tick()
{
    const int r = playingRow();
    if (r != shownRow) { shownRow = r; repaint (gridArea.toNearestInt().expanded (4)); }
}

void TablePage::play (bool on)
{
    proc.withLock ([&]
    {
        if (! on) proc.player.stopTablePreview();
        else if (bankView()) proc.player.previewBankTable (bankSlot(), instrument(), 12 * proc.editorState.octave + 1);
        else proc.player.previewTable (instrument(), 12 * proc.editorState.octave + 1);
    });
    if (on && bankView() && ! table().used() && onStatus) onStatus ("BANK SLOT " + hx (bankSlot() + 1) + " HAS NO ROWS - YOU HEAR " + insName (instrument()) + " PLAIN");
}

void TablePage::setOn (bool on)
{
    if (bankView()) { if (onStatus) onStatus ("A BANK TABLE HAS NO ON: &XX IN THE PATTERN TURNS IT ON FOR THAT NOTE"); return; }
    edit (on ? "TABLE ON" : "TABLE OFF", [on] (InstrumentTable& t) { t.on = on; });
    if (onStatus) onStatus (on ? (table().used() ? "TABLE ON: EVERY NOTE OF " + insName (instrument()) + " PLAYS WITH IT" : juce::String ("TABLE ON - IT'S EMPTY, SO NOTHING CHANGES YET"))
                               : juce::String ("TABLE OFF: NOTES PLAY AS THEY ARE ($XX STILL PLAYS IT ON A NOTE)"));
}

void TablePage::setSpeed (int ticks)
{
    const int v = juce::jlimit (0, 16, ticks);
    edit ("TABLE SPEED", [v] (InstrumentTable& t) { t.speed = v; }, true);
    if (onStatus) onStatus (v == 0 ? juce::String ("SPEED: A ROW A LINE (AS THE SONG'S SPEED)")
                                    : "SPEED: A ROW EVERY " + juce::String (v) + (v == 1 ? " TICK" : " TICKS"));
}

void TablePage::setNote (int r, int semis)
{
    if (r < 0 || r >= kTableRows) return;
    const int v = semis == kTableNoNote ? kTableNoNote : juce::jlimit (-48, 48, semis);
    edit ("TABLE NOTE", [r, v] (InstrumentTable& t) { t.rows[r].note = v; }, true);
}

void TablePage::setVol (int r, int vol)
{
    if (r < 0 || r >= kTableRows) return;
    const int v = vol == kTableNoVol ? kTableNoVol : juce::jlimit (0, 64, vol);
    edit ("TABLE VOL", [r, v] (InstrumentTable& t) { t.rows[r].vol = v; }, true);
}

void TablePage::setNewCommands (bool on)
{
    // (Test Build 6, D1) the song's NEW TABLE COMMANDS: its tables also run 0 3 4 5 6 7 A E4 E7 ED G K X0 X3 Y ! - a song from before
    // that holds one opens with it off and plays as it did, until it is turned on here (one undo step)
    if (proc.song.tableCommands2 == on) return;
    proc.history.settings (on ? "NEW TABLE COMMANDS ON" : "NEW TABLE COMMANDS OFF");
    proc.withLock ([&] { proc.song.tableCommands2 = on; });
    newCmdsBtn.setToggleState (on, juce::dontSendNotification);
    if (onStatus) onStatus (on ? "NEW TABLE COMMANDS ON: THIS SONG'S TABLES ALSO RUN 0 3 4 5 6 7 A E4 E7 ED G K X0 X3 Y ! (UNDO TURNS IT OFF)"
                               : "NEW TABLE COMMANDS OFF: THIS SONG'S TABLES PLAY AS THEY DID BEFORE TEST BUILD 6");
    repaint();
}

void TablePage::setFx (int r, int which, uint8_t cmd, uint8_t param, bool merge)
{
    if (r < 0 || r >= kTableRows) return;
    edit ("TABLE COMMAND", [r, which, cmd, param] (InstrumentTable& t)
    {
        if (which == 0) { t.rows[r].cmd = cmd; t.rows[r].param = param; }
        else { t.rows[r].cmd2 = cmd; t.rows[r].param2 = param; }
    }, merge);
    if (onStatus && ! (cmd == 0 && param == 0))
        onStatus (tableMeaning (cmd, param, proc.song.tableCommands2));
}

void TablePage::clearCell (int r, int c)
{
    if (c == 0) setNote (r, kTableNoNote);
    else if (c == 1) setVol (r, kTableNoVol);
    else setFx (r, c - 2, 0, 0);
}

void TablePage::clearTable()
{
    edit ("CLEAR TABLE", [] (InstrumentTable& t) { const bool on = t.on; t = InstrumentTable {}; t.on = on; });
    if (onStatus) onStatus ("TABLE CLEARED (UNDO BRINGS IT BACK)");
}

juce::StringArray TablePage::presetNames()
{
    juce::StringArray s;
    for (const auto& p : tableFactoryPresets()) s.add (p.name);
    return s;
}

void TablePage::applyPreset (int i)
{
    const auto& lib = tableFactoryPresets();
    if (i < 0 || i >= (int) lib.size()) return;
    applyTablePreset (lib[(size_t) i].table, lib[(size_t) i].name, lib[(size_t) i].category, lib[(size_t) i].usesNewCommands());
}

// ---------------------------------------------------------------- (Test Build 6, WP11) the preset browser
void TablePage::fillBrowser()
{
    std::vector<PresetBrowser::Item> items;
    const auto& lib = tableFactoryPresets();
    for (int i = 0; i < (int) lib.size(); ++i)
    {
        const auto& p = lib[(size_t) i];
        PresetBrowser::Item it;
        it.name = p.name; it.category = p.category; it.description = p.description; it.suits = p.suits; it.index = i;
        if (p.usesNewCommands()) it.badge = "NEW TABLE COMMANDS";
        items.push_back (it);
    }
    const auto mine = tablepresets::all();
    for (int i = 0; i < (int) mine.size(); ++i)
    {
        PresetBrowser::Item it;
        it.name = mine[(size_t) i].name; it.category = "MINE"; it.mine = true; it.index = i;
        int rows = 0; for (const auto& r : mine[(size_t) i].table.rows) rows += ! r.isEmpty();
        it.description = "Your table: " + juce::String (rows) + " row" + (rows == 1 ? "" : "s") + ", SPEED " + juce::String (mine[(size_t) i].table.speed);
        items.push_back (it);
    }
    juce::StringArray cats;
    for (const auto& c : tableFactoryCategories()) cats.add (c);
    const auto target = bankView() ? "INTO BANK TABLE " + hx (bankSlot() + 1) : "INTO INSTRUMENT " + hx (proc.editorState.instrument + 1) + "'S TABLE";
    browser->open ("TABLE PRESETS - LOAD " + target, std::move (items), cats, false);
}

void TablePage::showPresets (bool show)
{
    if (show)
    {
        if (helpShowing()) showHelp (false);
        if (browser == nullptr)
        {
            browser = std::make_unique<PresetBrowser>();
            browser->onClose = [this] { showPresets (false); };
            browser->onLoad = [this] (const PresetBrowser::Item& it)
            {
                if (it.mine)
                {
                    const auto mine = tablepresets::all();
                    if (it.index >= 0 && it.index < (int) mine.size()) requestTablePreset (mine[(size_t) it.index].table, mine[(size_t) it.index].name, "MINE", false);
                }
                else if (it.index >= 0 && it.index < (int) tableFactoryPresets().size())
                {
                    const auto& p = tableFactoryPresets()[(size_t) it.index];
                    requestTablePreset (p.table, p.name, p.category, p.usesNewCommands());
                }
            };
            browser->onSaveMine = [this]
            {
                juce::Component::SafePointer<TablePage> safe (this);
                auto* w = new juce::AlertWindow ("My table preset", "A name for this table", juce::MessageBoxIconType::NoIcon);
                w->addTextEditor ("name", bankView() && ! proc.song.tableBank[(size_t) bankSlot()].name.empty() ? juce::String (proc.song.tableBank[(size_t) bankSlot()].name) : juce::String ("MY TABLE"));
                w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey));
                w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
                w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r) { if (r == 1 && safe) safe->saveMyTablePreset (w->getTextEditorContents ("name")); }), true);
            };
            browser->onDelete = [this] (const PresetBrowser::Item& it)
            {
                tablepresets::remove (it.name.toStdString());
                if (onStatus) onStatus ("MY TABLE PRESET \"" + it.name + "\" DELETED");
                fillBrowser();
            };
            addChildComponent (*browser);
        }
        fillBrowser();
        browser->setVisible (true);
        browser->toFront (false);
        resized();
        browser->grabKeyboardFocus();
        if (onStatus) onStatus ("TABLE PRESETS: TYPE TO SEARCH, PICK A CATEGORY, ENTER OR LOAD COPIES IT INTO THE TABLE; ESC CLOSES");
    }
    else if (browser != nullptr && browser->isVisible())
    {
        browser->setVisible (false);
        grabKeyboardFocus();
    }
    repaint();
}

bool TablePage::presetsShowing() const { return browser != nullptr && browser->isVisible(); }

void TablePage::requestTablePreset (const InstrumentTable& t, const juce::String& name, const juce::String& category, bool newCommands)
{
    // a bank slot that holds rows is never replaced without asking
    if (bankView() && proc.song.tableBank[(size_t) bankSlot()].table.used())
    {
        juce::Component::SafePointer<TablePage> safe (this);
        const auto& b = proc.song.tableBank[(size_t) bankSlot()];
        const auto msg = "BANK TABLE " + hx (bankSlot() + 1) + (b.name.empty() ? juce::String() : " \"" + juce::String (b.name) + "\"") + " HOLDS A TABLE"
                       + (bankUses (proc.song, bankSlot()) > 0 ? " PLAYED BY " + juce::String (bankUses (proc.song, bankSlot())) + " NOTE(S)" : juce::String())
                       + ". REPLACE IT WITH \"" + name + "\"? (UNDO PUTS IT BACK)";
        auto* w = new juce::AlertWindow ("Replace a bank table", msg, juce::MessageBoxIconType::NoIcon);
        w->addButton ("REPLACE", 1);
        w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, t, name, category, newCommands] (int r)
        {
            if (! safe) return;
            if (r == 1) safe->applyTablePreset (t, name, category, newCommands);
            else if (safe->onStatus) safe->onStatus ("KEPT BANK TABLE " + hx (safe->bankSlot() + 1) + " AS IT WAS - PICK AN EMPTY SLOT (ADD) TO LOAD THE PRESET THERE");
        }), true);
        return;
    }
    applyTablePreset (t, name, category, newCommands);
}

void TablePage::applyTablePreset (const InstrumentTable& src, const juce::String& name, const juce::String& category, bool newCommands)
{
    const bool bank = bankView();
    auto& slot = proc.song.tableBank[(size_t) bankSlot()];
    const bool named = bank && ! slot.name.empty() && slot.name != ("TABLE " + hx (bankSlot() + 1)).toStdString();
    edit ("TABLE PRESET " + name, [&src] (InstrumentTable& t) { t = src; t.on = true; });
    if (bank)
    {
        // (outside the lock: names are never read by the audio thread) the slot takes the preset's name unless it has its own
        if (! named) slot.name = name.substring (0, kBankNameMax).toStdString();
        if (slot.category.empty() && category != "MINE") slot.category = category.substring (0, kBankCategoryMax).toStdString();
    }
    refilter();
    juce::String msg = bank ? "BANK TABLE " + hx (bankSlot() + 1) + ": " + name + " - &" + hx (bankSlot() + 1) + " IN THE PATTERN PLAYS IT ON A NOTE"
                            : "TABLE: " + name + " - ON. HOLD TO PLAY, OR PLAY THE INSTRUMENT";
    if (newCommands && ! proc.song.tableCommands2) msg += " - IT USES NEW TABLE COMMANDS: SWITCH NEW CMDS ON FOR THEM TO PLAY";
    if (onStatus) onStatus (msg);
    if (presetsShowing()) fillBrowser();
}

void TablePage::saveMyTablePreset (const juce::String& name)
{
    if (name.trim().isEmpty()) return;
    tablepresets::save (name, table());
    if (onStatus) onStatus ("SAVED AS MY TABLE PRESET \"" + name.toUpperCase().trim().substring (0, kBankNameMax) + "\" (PRESETS... > MINE)");
    if (presetsShowing()) fillBrowser();
}

// ---------------------------------------------------------------- (Test Build 4) the TABLE BANK
void TablePage::selectBankSlot (int slot)
{
    slot = juce::jlimit (0, kBankSlots - 1, slot);
    if (slot != proc.editorState.bankSlot) { play (false); row = 0; col = 0; digit = 0; negPending = false; }
    proc.editorState.bankSlot = slot;
    ensureSlotVisible();
    repaint();
    if (onStatus && bankView())
    {
        const auto& b = proc.song.tableBank[(size_t) slot];
        onStatus (b.present() ? "&" + hx (slot + 1) + " " + (b.name.empty() ? juce::String ("(NO NAME)") : juce::String (b.name).toUpperCase())
                                    + (b.category.empty() ? juce::String() : " - " + juce::String (b.category).toUpperCase())
                                    + " - USED BY " + juce::String (bankUses (proc.song, slot)) + " NOTE" + (bankUses (proc.song, slot) == 1 ? "" : "S") + " IN THE PATTERN"
                              : "SLOT " + hx (slot + 1) + " IS EMPTY - TYPE INTO THE TABLE OR PICK A PRESET TO FILL IT");
    }
}

int TablePage::addBankTable()
{
    const int s = firstFreeBankSlot (proc.song);
    if (s < 0) { if (onStatus) onStatus ("THE BANK IS FULL: ALL 255 SLOTS HOLD A TABLE"); return -1; }
    proc.history.bank (s, "ADD BANK TABLE");
    proc.song.tableBank[(size_t) s].name = ("TABLE " + hx (s + 1)).toStdString();   // (a name only: no rows yet, so nothing plays differently)
    if (! categoryFilter.isEmpty()) proc.song.tableBank[(size_t) s].category = categoryFilter.toStdString();
    proc.history.markChanged();
    refilter();
    selectBankSlot (s);
    listFocus = false;
    grabKeyboardFocus();
    if (onChanged) onChanged();
    if (onStatus) onStatus ("ADDED BANK TABLE " + hx (s + 1) + " - TYPE ITS ROWS OR PICK A PRESET; RENAME NAMES IT; &" + hx (s + 1) + " PLAYS IT ON A NOTE");
    return s;
}

int TablePage::cloneBankTable()
{
    const int from = bankSlot();
    const auto src = proc.song.tableBank[(size_t) from];
    if (! src.present()) { if (onStatus) onStatus ("SLOT " + hx (from + 1) + " IS EMPTY - NOTHING TO CLONE"); return -1; }
    const int s = firstFreeBankSlot (proc.song);
    if (s < 0) { if (onStatus) onStatus ("THE BANK IS FULL: ALL 255 SLOTS HOLD A TABLE"); return -1; }
    proc.history.bank (s, "CLONE BANK TABLE");
    auto& dst = proc.song.tableBank[(size_t) s];
    dst.name = (juce::String (src.name).substring (0, kBankNameMax - 2).trimEnd() + " 2").toStdString();
    dst.category = src.category;
    proc.withLock ([&] { dst.table = src.table; });
    refilter();
    selectBankSlot (s);
    if (onChanged) onChanged();
    if (onStatus) onStatus ("CLONED " + slotName (from) + " TO SLOT " + hx (s + 1));
    return s;
}

void TablePage::renameBankTable (const juce::String& typed)
{
    const int s = bankSlot();
    const auto name = capitalisedName (typed, kBankNameMax);
    if (name.toStdString() == proc.song.tableBank[(size_t) s].name) return;
    proc.history.bank (s, "RENAME BANK TABLE");
    proc.song.tableBank[(size_t) s].name = name.toStdString();
    proc.history.markChanged();
    refilter(); repaint();
    if (onChanged) onChanged();
}

void TablePage::setBankCategory (const juce::String& typed)
{
    const int s = bankSlot();
    const auto cat = typed.trim().substring (0, kBankCategoryMax).toUpperCase();
    if (cat.toStdString() == proc.song.tableBank[(size_t) s].category) return;
    proc.history.bank (s, "BANK TABLE CATEGORY");
    proc.song.tableBank[(size_t) s].category = cat.toStdString();
    proc.history.markChanged();
    refilter(); repaint();
    if (onChanged) onChanged();
    if (onStatus) onStatus (cat.isEmpty() ? "BANK TABLE " + hx (s + 1) + ": NO CATEGORY" : "BANK TABLE " + hx (s + 1) + " IN " + cat);
}

bool TablePage::deleteBankTable()
{
    const int s = bankSlot();
    if (! proc.song.tableBank[(size_t) s].present()) return false;
    const int uses = bankUses (proc.song, s);
    proc.history.bank (s, "DELETE BANK TABLE");
    BankTable gone;
    proc.withLock ([&] { std::swap (proc.song.tableBank[(size_t) s], gone); });   // (what was there is freed below, off the audio thread)
    refilter(); repaint();
    if (onChanged) onChanged();
    if (onStatus) onStatus ("DELETED BANK TABLE " + hx (s + 1) + (uses > 0 ? " - " + juce::String (uses) + " NOTE" + (uses == 1 ? "" : "S") + " WITH &" + hx (s + 1) + " NOW PLAY WITHOUT IT" : juce::String()) + " (UNDO BRINGS IT BACK)");
    return true;
}

int TablePage::copyInstrumentToBank()
{
    const int s = firstFreeBankSlot (proc.song);
    if (s < 0) { if (onStatus) onStatus ("THE BANK IS FULL: ALL 255 SLOTS HOLD A TABLE"); return -1; }
    const auto& in = proc.song.instruments[(size_t) instrument()];
    if (! in.table.used()) { if (onStatus) onStatus (insName (instrument()) + "'S TABLE IS EMPTY - NOTHING TO COPY"); return -1; }
    proc.history.bank (s, "TABLE TO BANK");
    auto& dst = proc.song.tableBank[(size_t) s];
    dst.name = (in.name.empty() ? "INSTRUMENT " + hx (instrument() + 1) : juce::String (in.name)).substring (0, kBankNameMax).toStdString();
    proc.withLock ([&] { dst.table = in.table; dst.table.on = false; });   // (the instrument's own TABLE ON is not touched)
    proc.editorState.bankSlot = s;
    refilter(); repaint();
    if (onChanged) onChanged();
    if (onStatus) onStatus (insName (instrument()) + "'S TABLE COPIED TO BANK SLOT " + hx (s + 1) + " - &" + hx (s + 1) + " PLAYS IT ON ANY NOTE");
    return s;
}

void TablePage::copyBankToInstrument()
{
    const int s = bankSlot();
    const auto src = proc.song.tableBank[(size_t) s].table;
    if (! src.used()) { if (onStatus) onStatus ("BANK SLOT " + hx (s + 1) + " HAS NO ROWS - NOTHING TO COPY"); return; }
    proc.history.instrument (instrument(), "BANK TABLE TO INSTRUMENT");
    proc.withLock ([&] { auto& t = proc.song.instruments[(size_t) instrument()].table; const bool on = t.on; t = src; t.on = on; });
    repaint();
    if (onChanged) onChanged();
    if (onStatus) onStatus ("BANK TABLE " + slotName (s) + " COPIED INTO " + insName (instrument()) + "'S TABLE (ITS ON / OFF AS IT WAS)");
}

bool TablePage::exportBankTable (const juce::File& f) const
{
    const auto& b = proc.song.tableBank[(size_t) bankSlot()];
    return b.present() && tablefile::writeTable (f, b);
}

bool TablePage::exportWholeBank (const juce::File& f) const { return tablefile::writeBank (f, proc.song.tableBank); }

bool TablePage::importBankTable (const juce::File& f, juce::String& error)
{
    BankTable t;
    if (! tablefile::readTable (f, t, error)) return false;
    const int s = bankSlot();
    if (t.name.empty()) t.name = f.getFileNameWithoutExtension().substring (0, kBankNameMax).toUpperCase().toStdString();
    proc.history.bank (s, "IMPORT TABLE");
    proc.withLock ([&] { std::swap (proc.song.tableBank[(size_t) s], t); });   // (the old one is freed below, off the audio thread)
    refilter(); repaint();
    if (onChanged) onChanged();
    if (onStatus) onStatus ("IMPORTED " + f.getFileName().toUpperCase() + " INTO BANK SLOT " + hx (s + 1));
    return true;
}

bool TablePage::importWholeBank (const juce::File& f, bool replaceAll, juce::String& error)
{
    std::vector<std::pair<int, BankTable>> got;
    if (! tablefile::readBank (f, got, error)) return false;
    if (got.empty()) { error = "THE FILE HAS NO TABLES"; return false; }
    // made off the lock: the new bank, each table in its own number when that is free (so &xx still means it)
    auto nb = std::make_unique<std::array<BankTable, kBankSlots>>();
    if (! replaceAll) *nb = proc.song.tableBank;
    int same = 0, moved = 0, left = 0;
    std::vector<std::pair<int, BankTable>> later;
    for (auto& [slot, t] : got)
    {
        if (slot >= 0 && ! (*nb)[(size_t) slot].present()) { (*nb)[(size_t) slot] = std::move (t); ++same; }
        else later.emplace_back (slot, std::move (t));
    }
    for (auto& [slot, t] : later)
    {
        int free = -1;
        for (int i = 0; i < kBankSlots; ++i) if (! (*nb)[(size_t) i].present()) { free = i; break; }
        if (free < 0) { ++left; continue; }
        (*nb)[(size_t) free] = std::move (t);
        ++moved;
    }
    proc.history.bank (-1, replaceAll ? "IMPORT BANK (REPLACE)" : "IMPORT BANK (ADD)");
    proc.withLock ([&] { for (int i = 0; i < kBankSlots; ++i) std::swap (proc.song.tableBank[(size_t) i], (*nb)[(size_t) i]); });
    nb.reset();   // (the bank that was there, freed here)
    refilter(); repaint();
    if (onChanged) onChanged();
    if (onStatus) onStatus ("IMPORTED " + juce::String (same + moved) + " TABLE" + (same + moved == 1 ? "" : "S") + " (" + juce::String (same) + " IN THEIR OWN NUMBERS"
                            + (moved > 0 ? ", " + juce::String (moved) + " IN THE FIRST FREE SLOTS - THEIR &XX NUMBERS CHANGED" : juce::String())
                            + (left > 0 ? ", " + juce::String (left) + " LEFT OUT: THE BANK IS FULL" : juce::String()) + ")");
    return true;
}

juce::StringArray TablePage::bankCategories() const
{
    juce::StringArray c;
    for (const auto& b : proc.song.tableBank) if (b.present() && ! b.category.empty()) c.addIfNotAlreadyThere (juce::String (b.category).toUpperCase());
    c.sort (true);
    return c;
}

void TablePage::setSearch (const juce::String& text)
{
    searchText = text.trim();
    if (search.getText() != text) search.setText (text, juce::dontSendNotification);
    refilter();
    if (! listed.empty() && std::find (listed.begin(), listed.end(), bankSlot()) == listed.end()) selectBankSlot (listed.front());
    repaint();
}

void TablePage::setCategoryFilter (const juce::String& category)
{
    categoryFilter = category.trim().toUpperCase();
    showViewButtons();
    refilter();
    if (! listed.empty() && std::find (listed.begin(), listed.end(), bankSlot()) == listed.end()) selectBankSlot (listed.front());
    repaint();
}

void TablePage::refilter()
{
    listed.clear();
    const auto q = searchText.toUpperCase();
    for (int i = 0; i < kBankSlots; ++i)
    {
        const auto& b = proc.song.tableBank[(size_t) i];
        if (! b.present() && ! showEmptySlots) continue;
        if (categoryFilter.isNotEmpty() && juce::String (b.category).toUpperCase() != categoryFilter) continue;
        if (q.isNotEmpty() && ! juce::String (b.name).toUpperCase().contains (q) && ! juce::String (b.category).toUpperCase().contains (q)
            && ! hx (i + 1).contains (q) && ! ("&" + hx (i + 1)).contains (q))
            continue;
        listed.push_back (i);
    }
    listTop = juce::jlimit (0, std::max (0, (int) listed.size() - 1), listTop);
}

float TablePage::listRowH() const { if (pol()) return std::round (modern::live().s (31)); return std::max (Theme::px * 11.0f, PixelFont::textHeight (Theme::px * 1.25f) + Theme::px * 4); }

void TablePage::ensureSlotVisible()
{
    const auto it = std::find (listed.begin(), listed.end(), bankSlot());
    if (it == listed.end()) return;
    const int idx = (int) (it - listed.begin());
    const int fits = std::max (1, (int) ((listArea.getHeight() - Theme::px * 4) / listRowH()));
    if (idx < listTop) listTop = idx;
    else if (idx >= listTop + fits) listTop = idx - fits + 1;
}

void TablePage::moveInList (int by)
{
    if (listed.empty()) return;
    auto it = std::find (listed.begin(), listed.end(), bankSlot());
    const int idx = it == listed.end() ? 0 : juce::jlimit (0, (int) listed.size() - 1, (int) (it - listed.begin()) + by);
    selectBankSlot (listed[(size_t) idx]);
}

void TablePage::chooseFile (bool save, const juce::String& title, const juce::String& pattern, std::function<void (const juce::File&)> then)
{
    juce::String said; const auto docs = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    const auto start = prv::storage::isSet (prv::storage::Place::Tables) ? prv::storage::startAt (prv::storage::Place::Tables, docs, said) : prv::storage::startAt (prv::storage::Place::Presets, docs, said);
    if (said.isNotEmpty() && onStatus) onStatus (said);
    chooser = std::make_unique<juce::FileChooser> (title, start, pattern);
    const int flags = (save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting : juce::FileBrowserComponent::openMode)
                    | juce::FileBrowserComponent::canSelectFiles;
    chooser->launchAsync (flags, [this, then] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f != juce::File()) then (f);
        grabKeyboardFocus();
    });
}

// ---------------------------------------------------------------- (Test Build 4) help
juce::String TablePage::helpText() const
{
    auto text = juce::String::fromUTF8 (PrvDocs::TABLE_HELP_txt, PrvDocs::TABLE_HELP_txtSize);
    juce::StringArray cmds;
    for (const auto& t : tableCommandList (proc.song.tableCommands2))
        cmds.add ("  " + juce::String (t.code).paddedRight (' ', 3) + " " + t.name + " - " + t.overview);
    text = text.replace ("{{TABLE_COMMANDS}}", cmds.joinIntoString ("\n"));
    for (const auto& c : commandList())
        if (c.cmd == kCmdBank)
            text = text.replace ("{{BANK_COMMAND}}", "  " + juce::String (c.code) + "XX  " + c.name + " - " + c.overview);
    return text;
}

void TablePage::showHelp (bool show)
{
    if (show)
    {
        if (help == nullptr)
        {
            help = std::make_unique<HelpPanel>();
            help->onClose = [this] { showHelp (false); };
            addChildComponent (*help);
        }
        help->text = helpText();
        help->setVisible (true);
        help->toFront (false);
        resized();
        help->scrollToSection (bankView() ? 5 : 1);
        help->grabKeyboardFocus();
        helpBtn.setToggleState (true, juce::dontSendNotification);
        if (onStatus) onStatus ("TABLE HELP - SCROLL OR USE THE ARROWS; ESC OR CLOSE HELP GOES BACK");
    }
    else if (help != nullptr && help->isVisible())
    {
        help->setVisible (false);
        helpBtn.setToggleState (false, juce::dontSendNotification);
        grabKeyboardFocus();   // (back to the TABLE page, where it was)
    }
    repaint();
}

bool TablePage::helpShowing() const { return help != nullptr && help->isVisible(); }
juce::Component* TablePage::helpPanel() const { return help.get(); }

// ---- drawing
float TablePage::textPx() const { return gridPx > 0 ? gridPx : Theme::px * 1.5f; }
float TablePage::rowH() const { return gridRowH > 0 ? gridRowH : textPx() * 10.0f; }

juce::Rectangle<float> TablePage::cellRect (int r, int c) const
{
    if (pol())
    {
        const float lw = std::min (modern::live().s (68), gridArea.getWidth() * 0.12f), w = (gridArea.getWidth() - lw) / 4.0f;
        return { gridArea.getX() + lw + w * (float) c, headArea.getBottom() + rowH() * (float) r, w, rowH() };
    }
    const float tp = textPx(), cw = tp * 6.0f;
    const float rowLabel = cw * 4;
    const float widths[4] = { cw * 5, cw * 4, cw * 5, cw * 5 };
    float x = gridArea.getX() + rowLabel;
    for (int k = 0; k < c; ++k) x += widths[k];
    return { x, headArea.getBottom() + rowH() * r, widths[c] - tp, rowH() };
}

juce::String TablePage::cellText (int r, int c) const
{
    const auto& rw = table().rows[(size_t) juce::jlimit (0, kTableRows - 1, r)];
    switch (c)
    {
        case 0: return rw.note == kTableNoNote ? juce::String ("---") : (rw.note < 0 ? "-" : "+") + juce::String (std::abs (rw.note)).paddedLeft ('0', 2);
        case 1: return rw.vol == kTableNoVol ? juce::String ("--") : hx (rw.vol);
        case 2: return rw.fx1Empty() ? juce::String ("---") : juce::String::charToString ((juce::juce_wchar) commandChar (rw.cmd)) + hx (rw.param);
        default: return rw.fx2Empty() ? juce::String ("---") : juce::String::charToString ((juce::juce_wchar) commandChar (rw.cmd2)) + hx (rw.param2);
    }
}

juce::String TablePage::helpFor() const
{
    const auto& rw = table().rows[(size_t) row];
    switch (col)
    {
        case 0: return "NOTE: SEMITONES FROM THE NOTE PLAYED. TYPE 7 FOR +07, -12 FOR AN OCTAVE DOWN; SHIFT+UP/DOWN NUDGES, ALT AN OCTAVE. EMPTY: THE PITCH STAYS.";
        case 1: return "VOL: 00-40 (40 = AS PLAYED), IN HEX. EMPTY: THE LEVEL STAYS.";
        default:
        {
            const uint8_t c = col == 2 ? rw.cmd : rw.cmd2, p = col == 2 ? rw.param : rw.param2;
            if (c == 0 && p == 0) return "COMMAND: TYPE ITS LETTER THEN TWO HEX DIGITS, OR RIGHT-CLICK FOR THE LIST. >XY LOOPS BACK TO ROW Y (X MORE TIMES; 0 FOR EVER).";
            return tableMeaning (c, p, proc.song.tableCommands2);   // (NEW-035: the table's meaning, not the pattern's)
        }
    }
}

bool TablePage::pol() const { return modern::live().polar() && modern::appliesTo (*this); }

// (PW.7) the approved TABLE: the instrument's table as wide as the page, or TABLE BANK - the bank at the left, its table at the right
void TablePage::layoutPolar()
{
    namespace P = modern::polar; const auto& T = modern::live();
    const bool bank = bankView(); const int kh = T.si (30), gap = T.si (7), pad = T.si (9), headH = T.si (32);
    P::Page page (T, getLocalBounds());
    page.key (closeBtn); page.key (helpBtn); page.key (playBtn); page.key (bankViewBtn); page.key (instView);
    titleArea = page.title();
    auto r = page.r;
    if (help != nullptr) help->setBounds (r);
    if (browser != nullptr) browser->setBounds (r);
    searchLabel = slotArea = {}; polarList = {}; search.setBounds ({}); listArea = {};
    auto step = [&] (juce::Rectangle<int>& row, PixButton& down, juce::Rectangle<float>& words, PixButton& up, int w)
    { down.setBounds (row.removeFromLeft (T.si (27))); row.removeFromLeft (T.si (4)); words = row.removeFromLeft (w).toFloat(); row.removeFromLeft (T.si (4)); up.setBounds (row.removeFromLeft (T.si (27))); row.removeFromLeft (T.si (6)); };
    if (bank)
    {
        auto left = r.removeFromLeft (std::max (T.si (330), r.getWidth() / 3)); r.removeFromLeft (gap);
        polarList = left.toFloat();
        auto in = left.reduced (pad, 0).withTrimmedBottom (pad); in.removeFromTop (headH);
        search.setBounds (in.removeFromTop (T.si (34))); in.removeFromTop (gap);
        P::searchBox (search, T, "SEARCH NAME, CATEGORY OR NUMBER");
        P::flowKeys (in, T, { &filterBtn, &emptyBtn }, kh); in.removeFromTop (gap);
        const int fh = P::flowKeys (in, T, { &addBtn, &editBtn, &cloneBtn, &renameBtn, &catBtn, &deleteBtn, &importBtn, &exportBtn }, kh, false);
        auto keys = in.removeFromBottom (fh); in.removeFromBottom (gap);
        P::flowKeys (keys, T, { &addBtn, &editBtn, &cloneBtn, &renameBtn, &catBtn, &deleteBtn, &importBtn, &exportBtn }, kh);
        listArea = in.toFloat();
        ensureSlotVisible();
    }
    polarBox = r.toFloat();
    auto in = r.reduced (pad, 0).withTrimmedBottom (pad); in.removeFromTop (headH);
    {
        // ON, the speed, what is done with the table; at the end the instrument (the bank: the sound it is heard with)
        auto bar = in.removeFromTop (kh); in.removeFromTop (gap);
        const int iw = std::min (T.si (190), bar.getWidth() / 4);
        const auto whole = bar;
        insUp.setBounds (bar.removeFromRight (T.si (27))); bar.removeFromRight (T.si (4)); insArea = bar.removeFromRight (iw).toFloat(); bar.removeFromRight (T.si (4)); insDown.setBounds (bar.removeFromRight (T.si (27))); bar.removeFromRight (T.si (8));
        if (! bank) { onBtn.setBounds (bar.removeFromLeft (P::keyW (T, "ON"))); bar.removeFromLeft (T.si (4)); } else onBtn.setBounds ({});
        step (bar, speedDown, speedArea, speedUp, T.si (86));
        const std::initializer_list<PixButton*> keys { &newCmdsBtn, &presetBtn, &copyBtn, &pasteBtn, &clearBtn, &toBankBtn, &toInstBtn };
        auto one = bar;
        if (P::flowKeys (one, T, keys, kh, false) > kh) { auto more = in; P::flowKeys (in, T, keys, kh); in.removeFromTop (gap); juce::ignoreUnused (more); }
    }
    // the table: ROW, then four columns the same width; its rows as tall as the page allows, up to the approved 29
    helpArea = in.removeFromBottom (T.si (24)).toFloat(); in.removeFromBottom (T.si (4));
    gridRowH = std::floor (std::min (T.s (31), (float) in.getHeight() / (float) (kTableRows + 1)));
    gridPx = Theme::px;
    gridArea = in.toFloat().withHeight (gridRowH * (float) (kTableRows + 1) + 1.0f);
    headArea = gridArea.withHeight (gridRowH);
}
void TablePage::paintPolar (juce::Graphics& g)
{
    namespace P = modern::polar; const auto& T = modern::live(); const bool bank = bankView(); const auto& t = table();
    g.fillAll (T.window);
    P::pageTitle (g, titleArea, T, "TABLE");
    const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    auto words = [&] (const juce::String& s, juce::Rectangle<float> r, float px, juce::Colour c, juce::Justification j) { g.setFont (T.label (P::css (px))); g.setColour (c); g.drawText (s, r, j, true); };
    P::module (g, polarBox, T);
    juce::String head;
    if (bank)
    {
        const auto& b = proc.song.tableBank[(size_t) bankSlot()];
        head = "BANK TABLE " + hx (bankSlot() + 1) + dot + (b.present() ? (b.name.empty() ? juce::String ("NO NAME") : juce::String (b.name)) : juce::String ("EMPTY SLOT")) + (b.category.empty() ? juce::String() : dot + juce::String (b.category));
        P::module (g, polarList, T); P::moduleHeading (g, polarList.withHeight (T.s (32)).reduced (T.s (9), 0).translated (0, T.s (2)), T, "TABLE BANK");
        g.setColour (P::col::input); g.fillRoundedRectangle (listArea, T.s (3)); g.setColour (P::col::of (0x344550)); g.drawRoundedRectangle (listArea.reduced (0.5f), T.s (3), 1.0f);
        const float lh = listRowH(); const int fits = std::max (1, (int) ((listArea.getHeight() - Theme::px * 4) / lh)); float y = listArea.getY() + Theme::px * 2;
        if (listed.empty()) words (searchText.isNotEmpty() || categoryFilter.isNotEmpty() ? "NOTHING MATCHES" : "EMPTY - ADD MAKES A TABLE", listArea.reduced (T.s (10), T.s (6)).withHeight (lh), 13, P::col::soft, juce::Justification::centredLeft);
        for (int k = listTop; k < (int) listed.size() && k < listTop + fits; ++k, y += lh)
        {
            const int s = listed[(size_t) k]; const auto& e = proc.song.tableBank[(size_t) s];
            const auto rr = juce::Rectangle<float> (listArea.getX() + T.s (3), y, listArea.getWidth() - T.s (6), lh - T.s (2));
            P::listRow (g, rr, T, s == bankSlot());
            const auto ink = e.present() ? T.text : P::col::of (0x7c8f9f);
            P::cell (g, rr, T, hx (s + 1), 0.0f, 0.14f, s == bankSlot() ? P::col::value : ink);
            P::cell (g, rr, T, e.present() ? (e.name.empty() ? juce::String ("(NO NAME)") : juce::String (e.name).toUpperCase()) : juce::String ("-"), 0.14f, 0.68f, ink);
            P::cell (g, rr, T, juce::String (e.category), 0.68f, 1.0f, P::col::of (0xb4c5d1));
        }
    }
    else head = "INSTRUMENT " + insName (instrument());
    P::moduleHeading (g, polarBox.withHeight (T.s (32)).reduced (T.s (9), 0).translated (0, T.s (2)), T, head);
    words (t.speed == 0 ? juce::String ("SPEED: LINE") : "SPEED " + juce::String (t.speed), speedArea, 13, T.text, juce::Justification::centred);
    P::field (g, insArea, T); words ((bank ? "PLAY WITH " : "") + insName (instrument()), insArea.reduced (T.s (8), 0), 12.5f, T.text, juce::Justification::centredLeft);
    // the table
    g.setColour (P::col::input); g.fillRoundedRectangle (gridArea, T.s (3));
    g.setColour (P::col::of (0x263340)); g.fillRect (headArea);
    static const char* heads[4] = { "NOTE", "VOL", "FX1", "FX2" };
    const auto mono = T.mono (std::min (P::css (13.5f), gridRowH / T.scale * 0.68f)); g.setFont (mono);
    auto rowCell = [&] (float y) { return juce::Rectangle<float> (gridArea.getX(), y, cellRect (0, 0).getX() - gridArea.getX(), gridRowH); };
    g.setColour (P::col::of (0xa3bed0)); g.drawText ("ROW", rowCell (headArea.getY()), juce::Justification::centred);
    for (int c = 0; c < 4; ++c) g.drawText (heads[c], cellRect (0, c).withY (headArea.getY()), juce::Justification::centred);
    const int playing = shownRow >= 0 ? shownRow : playingRow(); const bool active = ! bank || ! listFocus;
    for (int r = 0; r < kTableRows; ++r)
    {
        const auto line = juce::Rectangle<float> (gridArea.getX(), cellRect (r, 0).getY(), gridArea.getWidth(), gridRowH);
        if (r % 4 == 0) { g.setColour (P::col::rowBeat); g.fillRect (line); }
        if (r == playing && playing >= 0) { g.setColour (P::col::of (0x5fc98f).withAlpha (0.28f)); g.fillRect (line); }
        if (r == row && active) { g.setColour (P::col::rowActive); g.fillRect (line); g.setColour (P::col::rowActiveEdge); g.fillRect (line.withHeight (1.0f)); g.fillRect (line.withTop (line.getBottom() - 1.0f)); }
        else { g.setColour (P::col::of (0x283744)); g.fillRect (line.withTop (line.getBottom() - 1.0f)); }
        g.setFont (mono); g.setColour (r == row && active ? T.text : P::col::of (0x9db3c4)); g.drawText (hx (r), rowCell (line.getY()), juce::Justification::centred);
        for (int c = 0; c < 4; ++c)
        {
            const auto cr = cellRect (r, c); auto text = cellText (r, c); const bool empty = text.containsOnly ("-");
            if (r == row && c == col && active) { const auto b = cr.withSizeKeepingCentre (std::min (cr.getWidth() - 4.0f, T.s (92)), cr.getHeight() - T.s (5)); g.setColour (P::col::of (0x1f6078)); g.fillRoundedRectangle (b, T.s (2)); g.setColour (P::col::focus); g.drawRoundedRectangle (b.reduced (0.5f), T.s (2), 1.0f); }
            if (empty) text = juce::String::repeatedString (juce::String::fromUTF8 ("\xc2\xb7"), c == 1 ? 2 : 3);
            g.setColour (empty ? P::col::of (0x6f8ba0) : c == 0 ? P::col::note : c == 1 ? P::col::vol : P::col::fx); g.drawText (text, cr, juce::Justification::centred);
        }
    }
    g.setColour (P::col::of (0x344550)); g.drawRoundedRectangle (gridArea.reduced (0.5f), T.s (3), 1.0f);
    words (bank && listFocus ? juce::String ("UP / DOWN PICK A TABLE") + dot + "TAB OR EDIT CHANGES IT" + dot + "SPACE: HEAR IT" + dot + "&XX IN THE PATTERN PLAYS BANK TABLE XX" : helpFor(), helpArea, 12, P::col::soft, juce::Justification::centredLeft);
}

void TablePage::paint (juce::Graphics& g)
{
    newCmdsBtn.setToggleState (proc.song.tableCommands2, juce::dontSendNotification);
    if (pol()) { paintPolar (g); return; }
    newCmdsBtn.setToggleState (proc.song.tableCommands2, juce::dontSendNotification);   // (Test Build 6: the song's switch, as it is now)
    const auto& pal = Theme::palFor (*this);
    const auto& sk = Theme::skin;
    const float px = Theme::px, tp = textPx();
    const bool bank = bankView();
    g.fillAll (pal.panel);
    PixelFont::drawLeft (g, "TABLE", titleArea, px, pal.ink);
    // the instrument: the table's owner (INSTRUMENT TABLE), the sound the audition plays (TABLE BANK)
    g.setColour (sk.bg);
    g.fillRect (insArea);
    Theme::bevel (g, insArea, false, std::max (1.0f, px * 0.5f), pal);
    auto nm = (bank ? "PLAY WITH " : "") + insName (instrument());
    while (nm.length() > 3 && PixelFont::textWidth (nm, px) > insArea.getWidth() - px * 3) nm = nm.dropLastCharacters (1);
    PixelFont::drawLeft (g, nm, insArea.withTrimmedLeft (px * 2), px, sk.text);
    const auto& t = table();
    PixelFont::drawCentred (g, t.speed == 0 ? juce::String ("SPEED: A LINE") : "SPEED " + juce::String (t.speed) + (t.speed == 1 ? " TICK" : " TICKS"), speedArea, px, pal.ink);

    if (bank)
    {
        // the bank slot being edited: &xx, its name and category
        const auto& b = proc.song.tableBank[(size_t) bankSlot()];
        g.setColour (sk.bg);
        g.fillRect (slotArea);
        Theme::bevel (g, slotArea, false, std::max (1.0f, px * 0.5f), pal);
        auto head = "&" + hx (bankSlot() + 1) + " " + (b.present() ? (b.name.empty() ? juce::String ("(NO NAME)") : juce::String (b.name).toUpperCase()) : juce::String ("(EMPTY SLOT)"))
                  + (b.category.empty() ? juce::String() : " - " + juce::String (b.category).toUpperCase());
        while (head.length() > 3 && PixelFont::textWidth (head, px) > slotArea.getWidth() - px * 3) head = head.dropLastCharacters (1);
        PixelFont::drawLeft (g, head, slotArea.withTrimmedLeft (px * 2), px, sk.hot);
        PixelFont::drawLeft (g, "SEARCH", searchLabel, px, pal.ink);
        // the list: number, name, category
        g.setColour (sk.bg);
        g.fillRect (listArea);
        Theme::bevel (g, listArea, false, std::max (1.0f, px * 0.5f), pal);
        const float lh = listRowH(), lp = px * 1.25f;
        const int fits = std::max (1, (int) ((listArea.getHeight() - px * 4) / lh));
        float y = listArea.getY() + px * 2;
        if (listed.empty())
            PixelFont::drawLeft (g, searchText.isNotEmpty() || categoryFilter.isNotEmpty() ? "NOTHING MATCHES" : "EMPTY - ADD MAKES A TABLE",
                                 { listArea.getX() + px * 3, y, listArea.getWidth() - px * 6, lh }, lp, sk.dim);
        for (int k = listTop; k < (int) listed.size() && k < listTop + fits; ++k)
        {
            const int s = listed[(size_t) k];
            const auto& e = proc.song.tableBank[(size_t) s];
            const juce::Rectangle<float> rr (listArea.getX() + px, y, listArea.getWidth() - px * 2, lh);
            if (s == bankSlot())
            {
                g.setColour (listFocus && hasKeyboardFocus (false) ? sk.cursor : sk.cursor.withAlpha (0.45f));
                g.fillRect (rr);
                if (listFocus) { g.setColour (sk.cursorEdge); g.drawRect (rr, std::max (1.0f, px * 0.5f)); }
            }
            const auto colour = e.present() ? sk.text : sk.dim;
            PixelFont::drawLeft (g, hx (s + 1), rr.withTrimmedLeft (px * 2), lp, s == bankSlot() ? sk.text : sk.hot);
            const float nameX = px * 2 + lp * 6 * 3;
            const float catW = std::min (rr.getWidth() * 0.38f, lp * 6 * 9);
            auto name = e.present() ? (e.name.empty() ? juce::String ("(NO NAME)") : juce::String (e.name).toUpperCase()) : juce::String ("-");
            const float nameW = rr.getWidth() - nameX - catW - px * 2;
            while (name.length() > 2 && PixelFont::textWidth (name, lp) > nameW) name = name.dropLastCharacters (1);
            PixelFont::drawLeft (g, name, rr.withTrimmedLeft (nameX).withWidth (nameW), lp, colour);
            auto cat = juce::String (e.category).toUpperCase();
            while (cat.length() > 2 && PixelFont::textWidth (cat, lp) > catW) cat = cat.dropLastCharacters (1);
            PixelFont::drawLeft (g, cat, rr.withLeft (rr.getRight() - catW), lp, sk.dim);
            y += lh;
        }
        if ((int) listed.size() > fits)
            PixelFont::drawLeft (g, juce::String (listTop + 1) + "-" + juce::String (std::min ((int) listed.size(), listTop + fits)) + " OF " + juce::String ((int) listed.size()),
                                 { listArea.getX() + px * 2, listArea.getBottom() + px, listArea.getWidth(), PixelFont::textHeight (px) + px }, px, pal.ink);
    }

    // the grid
    g.setColour (sk.bg);
    g.fillRect (gridArea);
    Theme::bevel (g, gridArea, false, std::max (1.0f, px * 0.5f), pal);
    static const char* heads[4] = { "NOTE", "VOL", "FX1", "FX2" };
    PixelFont::drawLeft (g, "ROW", headArea.withX (gridArea.getX() + tp * 3).withWidth (tp * 6 * 4), tp, sk.dim);
    for (int c = 0; c < 4; ++c)
        PixelFont::drawLeft (g, heads[c], cellRect (0, c).withY (headArea.getY()).withHeight (headArea.getHeight()), tp, sk.dim);
    const int playing = shownRow >= 0 ? shownRow : playingRow();
    const bool gridActive = ! bank || ! listFocus;
    for (int r = 0; r < kTableRows; ++r)
    {
        const auto line = juce::Rectangle<float> (gridArea.getX() + px, cellRect (r, 0).getY(), gridArea.getWidth() - px * 2, rowH());
        if (r % 4 == 0) { g.setColour (sk.band.withAlpha (0.5f)); g.fillRect (line); }
        if (r == playing && playing >= 0) { g.setColour (sk.accentSel.withAlpha (0.35f)); g.fillRect (line); }
        if (r == row && gridActive) { g.setColour (sk.cursor.withAlpha (0.35f)); g.fillRect (line); }
        PixelFont::drawLeft (g, hx (r), line.withTrimmedLeft (tp * 3).withWidth (tp * 6 * 3), tp, sk.dim);
        for (int c = 0; c < 4; ++c)
        {
            const auto cr = cellRect (r, c);
            const auto text = cellText (r, c);
            const bool empty = text.startsWith ("-") && text.containsOnly ("-");
            if (r == row && c == col && gridActive)
            {
                g.setColour (sk.cursor);
                g.fillRect (cr.reduced (0, px * 0.5f));
                g.setColour (sk.cursorEdge);
                g.drawRect (cr.reduced (0, px * 0.5f), std::max (1.0f, px * 0.5f));
            }
            PixelFont::drawLeft (g, text, cr.withTrimmedLeft (tp), tp, empty ? sk.dim : sk.text);
        }
    }
    if (helpArea.getWidth() < px * 6 * 12 || helpArea.getHeight() < px * 30) return;
    // the help for the cursor's cell
    Theme::panelBox (g, helpArea, bank && listFocus ? juce::String ("TABLE BANK") : "ROW " + hx (row) + " " + juce::String (heads[col]), pal);
    auto h = helpArea.reduced (px * 4).withTrimmedTop (px * 10);
    const float lineH = PixelFont::textHeight (px) + px * 4;
    auto para = [&] (const juce::String& text)
    {
        // word-wrapped to the box (never cut short): what doesn't fit below is left out whole
        juce::String lineText;
        for (const auto& w : juce::StringArray::fromTokens (text, " ", ""))
        {
            const auto trial = lineText.isEmpty() ? w : lineText + " " + w;
            if (PixelFont::textWidth (trial, px) > h.getWidth() && lineText.isNotEmpty())
            {
                if (h.getHeight() >= lineH) PixelFont::drawLeft (g, lineText, h.removeFromTop (lineH), px, pal.ink);
                lineText = w;
            }
            else lineText = trial;
        }
        if (lineText.isNotEmpty() && h.getHeight() >= lineH) PixelFont::drawLeft (g, lineText, h.removeFromTop (lineH), px, pal.ink);
        if (h.getHeight() >= lineH) h.removeFromTop (lineH * 0.5f);
    };
    if (bank)
    {
        para (listFocus ? juce::String ("UP / DOWN PICK A TABLE. TAB OR EDIT: EDIT IT. SPACE: HEAR IT WITH THE INSTRUMENT ABOVE.") : helpFor());
        para ("&XX IN THE PATTERN PLAYS BANK TABLE XX WITH THAT NOTE ONLY. IT WINS OVER $XX AND THE INSTRUMENT'S OWN TABLE.");
        para ("&00, OR AN EMPTY SLOT: NO EFFECT.");
        para ("? EXPLAINS IT ALL.");
        return;
    }
    para (helpFor());
    para ("ON: EVERY NOTE OF THE INSTRUMENT PLAYS WITH ITS TABLE.");
    para ("$XX IN THE PATTERN: THAT NOTE PLAYS WITH INSTRUMENT XX'S TABLE.");
    para ("SPEED: TICKS A ROW (0 = A ROW A LINE).");
    para ("DELETE CLEARS A CELL. ARROWS MOVE. SPACE PLAYS. ? EXPLAINS TABLES.");
}

void TablePage::resized()
{
    if (pol()) { layoutPolar(); return; }
    const float px = Theme::px;
    auto charsW = [px] (int c) { return (int) (px * 6 * c + px * 4); };
    const int rH = (int) (px * 11), gap = (int) px;
    const bool bank = bankView();
    auto r = getLocalBounds().reduced ((int) (px * 3));
    // the title row: TABLE, the two views, ? and CLOSE
    auto top = r.removeFromTop (rH);
    closeBtn.setBounds (top.removeFromRight (charsW (5))); top.removeFromRight (gap * 2);
    helpBtn.setBounds (top.removeFromRight (charsW (1) + (int) (px * 4))); top.removeFromRight (gap * 4);
    titleArea = top.removeFromLeft (charsW (6)).toFloat();
    instView.setBounds (top.removeFromLeft (std::min (charsW (16), std::max (charsW (8), top.getWidth() / 2 - gap)))); top.removeFromLeft (gap);
    bankViewBtn.setBounds (top.removeFromLeft (std::min (charsW (10), top.getWidth())));
    r.removeFromTop (gap * 2);
    if (help != nullptr) help->setBounds (r);
    if (browser != nullptr) browser->setBounds (r);

    // a row of buttons, wrapped onto a second row when the window is narrow (nothing overlaps or is hidden)
    auto flow = [&] (juce::Rectangle<int>& area, std::initializer_list<std::pair<juce::Component*, int>> items, int spacing)
    {
        auto bar = area.removeFromTop (rH);
        for (const auto& [c, w] : items)
        {
            if (! c->isVisible()) continue;
            if (w > bar.getWidth() && bar.getWidth() < area.getWidth()) { area.removeFromTop (gap * 2); bar = area.removeFromTop (rH); }
            c->setBounds (bar.removeFromLeft (w)); bar.removeFromLeft (spacing);
        }
    };
    // the instrument and the table's SPEED (both views)
    {
        auto bar = r.removeFromTop (rH);
        insDown.setBounds (bar.removeFromLeft (charsW (1))); bar.removeFromLeft (gap);
        insArea = bar.removeFromLeft (charsW (bank ? 26 : 22)).toFloat(); bar.removeFromLeft (gap);
        insUp.setBounds (bar.removeFromLeft (charsW (1))); bar.removeFromLeft (gap * 4);
        if (! bank) { onBtn.setBounds (bar.removeFromLeft (charsW (2))); bar.removeFromLeft (gap * 4); }
        speedDown.setBounds (bar.removeFromLeft (charsW (1)));
        speedArea = bar.removeFromLeft (charsW (14)).toFloat();
        speedUp.setBounds (bar.removeFromLeft (charsW (1))); bar.removeFromLeft (gap * 4);
        r.removeFromTop (gap * 2);
        flow (r, { { &presetBtn, charsW (10) }, { &copyBtn, charsW (4) }, { &pasteBtn, charsW (5) }, { &clearBtn, charsW (5) },
                   { &toBankBtn, charsW (7) }, { &toInstBtn, charsW (13) }, { &newCmdsBtn, charsW (12) } }, gap);
        if (bank)
        {
            r.removeFromTop (gap * 2);
            flow (r, { { &addBtn, charsW (3) }, { &editBtn, charsW (4) }, { &cloneBtn, charsW (5) }, { &renameBtn, charsW (6) }, { &catBtn, charsW (8) },
                       { &deleteBtn, charsW (6) }, { &importBtn, charsW (9) }, { &exportBtn, charsW (9) } }, gap);
        }
    }
    r.removeFromTop (gap * 2);
    auto playRow = r.removeFromBottom (rH);
    playBtn.setBounds (playRow.removeFromLeft (charsW (14)));
    r.removeFromBottom (gap * 2);
    if (bank)
    {
        // the bank: search and the list on the left, the slot's name over the table editor on the right
        auto left = r.removeFromLeft (juce::jlimit (charsW (24), charsW (40), r.getWidth() * 2 / 5));
        r.removeFromLeft (gap * 4);
        auto sRow = left.removeFromTop (rH);
        searchLabel = sRow.removeFromLeft (charsW (6)).toFloat();
        search.setBounds (sRow);
        // big, high-contrast text (the owner's request for screens): POLAR's own face where it applies
        search.setFont (modern::appliesTo (*this) ? modern::live().mono ((float) rH / modern::live().scale * 0.62f)
                                                  : juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), std::max (13.0f, (float) rH * 0.78f), juce::Font::bold)));
        search.setTextToShowWhenEmpty ("SEARCH NAME, CATEGORY OR NUMBER", Theme::skin.text.withAlpha (0.62f));
        search.applyFontToAllText (search.getFont());
        search.setColour (juce::TextEditor::backgroundColourId, Theme::skin.bg);
        search.setColour (juce::TextEditor::textColourId, Theme::skin.text);
        search.setColour (juce::TextEditor::outlineColourId, Theme::skin.dim);
        search.setColour (juce::TextEditor::focusedOutlineColourId, Theme::skin.hot);
        search.setColour (juce::CaretComponent::caretColourId, Theme::skin.text);
        left.removeFromTop (gap * 2);
        auto fRow = left.removeFromTop (rH);
        emptyBtn.setBounds (fRow.removeFromRight (charsW (11))); fRow.removeFromRight (gap);
        filterBtn.setBounds (fRow);
        left.removeFromTop (gap * 2);
        listArea = left.withTrimmedBottom ((int) (PixelFont::textHeight (px) + px * 2)).toFloat();
        slotArea = r.removeFromTop (rH).toFloat();
        r.removeFromTop (gap * 2);
        ensureSlotVisible();
    }
    else
    {
        search.setBounds ({}); listArea = {}; slotArea = {};
    }
    // the grid: its text as big as lets all 16 rows and the heading fit (up to 1.5x); the help beside it when there's room
    gridRowH = std::min (Theme::px * 15.0f, ((float) r.getHeight() - px * 4) / (float) (kTableRows + 1));
    gridPx = std::max (Theme::px, std::min (Theme::px * 1.5f, gridRowH / 9.0f));
    const float tp = textPx();
    const float gridW = tp * 6 * 23 + tp * 4;
    const float needH = rowH() * (kTableRows + 1) + px * 4;
    gridArea = r.toFloat().removeFromLeft (std::min ((float) r.getWidth() * (bank ? 1.0f : 0.62f), gridW)).withHeight (std::min ((float) r.getHeight(), needH));
    headArea = gridArea.withHeight (rowH()).translated (0, px * 2);
    helpArea = r.toFloat().withTrimmedLeft (gridArea.getWidth() + px * 4);
}

// ---- mouse and keys
void TablePage::mouseDown (const juce::MouseEvent& e)
{
    if (picker != nullptr && picker->isVisible()) { closeCommandMenu(); return; }   // (a click beside the window: as ESC)
    grabKeyboardFocus();
    if (bankView() && listArea.contains (e.position))
    {
        const int k = listTop + (int) ((e.position.y - listArea.getY() - Theme::px * 2) / listRowH());
        if (k >= 0 && k < (int) listed.size()) selectBankSlot (listed[(size_t) k]);
        listFocus = true;
        repaint();
        return;
    }
    for (int r = 0; r < kTableRows; ++r)
        for (int c = 0; c < 4; ++c)
            if (cellRect (r, c).contains (e.position))
            {
                row = r; col = c; digit = 0; negPending = false;
                listFocus = false;
                repaint();
                if (e.mods.isPopupMenu() && c >= 2) showFxMenu (r, c - 2);
                else if (e.mods.isPopupMenu()) clearCell (r, c);
                return;
            }
}

void TablePage::mouseDoubleClick (const juce::MouseEvent& e)
{
    // a table in the bank list: edit it
    if (bankView() && listArea.contains (e.position)) { listFocus = false; grabKeyboardFocus(); repaint(); }
}

void TablePage::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (bankView() && listArea.contains (e.position))
    {
        const int fits = std::max (1, (int) ((listArea.getHeight() - Theme::px * 4) / listRowH()));
        listTop = juce::jlimit (0, std::max (0, (int) listed.size() - fits), listTop + (w.deltaY > 0 ? -1 : 1) * 3);
        repaint();
        return;
    }
    for (int r = 0; r < kTableRows; ++r)
        for (int c = 0; c < 2; ++c)
            if (cellRect (r, c).contains (e.position))
            {
                const int d = w.deltaY > 0 ? 1 : -1;
                const auto& rw = table().rows[(size_t) r];
                if (c == 0) setNote (r, rw.note == kTableNoNote ? 0 : rw.note + d);
                else setVol (r, rw.vol == kTableNoVol ? 0x40 : rw.vol + d);
                row = r; col = c;
                return;
            }
}

void TablePage::showFxMenu (int r, int which)
{
    // (Test Build 6, WP1) the pattern's EFFECT COMMANDS window, with the commands a table runs
    if (picker == nullptr)
    {
        picker = std::make_unique<CommandPicker>();
        picker->onPick = [this] (const CommandInfo& c) { setFx (pickRow, pickWhich, c.cmd, c.param, false); closeCommandMenu(); };
        picker->onCancel = [this] { closeCommandMenu(); };
        picker->onClear = [this] { setFx (pickRow, pickWhich, 0, 0, false); closeCommandMenu(); };
        picker->describe = [this] (uint8_t cm, uint8_t pa) { return juce::String (describeTableCommand (cm, pa, proc.song.tableCommands2)); };
        // over the whole window, as the pattern's (the side panels stay behind it)
        if (auto* top = getParentComponent()) top->addChildComponent (*picker);
        else addChildComponent (*picker);
    }
    picker->entries = &tableCommandList (proc.song.tableCommands2);   // (Test Build 6, D1: with NEW TABLE COMMANDS, its commands too)
    pickRow = juce::jlimit (0, kTableRows - 1, r);
    pickWhich = juce::jlimit (0, 1, which);
    row = pickRow; col = pickWhich + 2; digit = 0;
    const auto& rw = table().rows[(size_t) pickRow];
    const uint8_t c = pickWhich == 0 ? rw.cmd : rw.cmd2, p = pickWhich == 0 ? rw.param : rw.param2;
    // placed as the pattern's (PatternEditor::placePicker): across the window, from the top of this page down
    const float px = Theme::px;
    auto* parent = picker->getParentComponent();
    auto area = (parent == this ? getLocalBounds() : parent->getLocalBounds().withTop (getY()).withBottom (getBottom())).reduced ((int) (px * 3));
    const int want = (int) (px * PixelFont::kCellW * 100 + px * 16);
    picker->place = "TABLE " + hx ((bankView() ? bankSlot() : instrument()) + 1) + " / ROW " + hx (pickRow) + " / FX" + juce::String (pickWhich + 1);
    if (picker->pol() && parent != this) picker->setBounds (parent->getLocalBounds()); else
    picker->setBounds (area.withSizeKeepingCentre (std::min (area.getWidth(), want), area.getHeight()));
    picker->open (c == 0 && p == 0 ? -1 : c, p);
    picker->setVisible (true);
    picker->toFront (true);
    picker->grabKeyboardFocus();
    if (onStatus) onStatus ("TABLE COMMAND, ROW " + hx (pickRow) + " FX" + juce::String (pickWhich + 1) + " - PICK ONE, ENTER PUTS IT IN, DEL CLEARS, ESC GOES BACK");
}

void TablePage::closeCommandMenu()
{
    if (picker != nullptr) picker->setVisible (false);
    grabKeyboardFocus();
    repaint();
}

void TablePage::moveCursor (int dr, int dc)
{
    row = juce::jlimit (0, kTableRows - 1, row + dr);
    col = juce::jlimit (0, 3, col + dc);
    digit = 0; negPending = false;
    repaint();
}

bool TablePage::typeKey (juce::juce_wchar ch)
{
    auto& rw = table().rows[(size_t) row];
    const juce::juce_wchar up = juce::CharacterFunctions::toUpperCase (ch);
    auto hexVal = [] (juce::juce_wchar c) { return c >= '0' && c <= '9' ? (int) (c - '0') : c >= 'A' && c <= 'F' ? (int) (c - 'A' + 10) : -1; };
    if (col == 0)
    {
        if (ch == '-' || ch == '+')
        {
            // (NEW-033, Test Build 4) over a value: its sign flips at once, and a number typed next keeps that sign
            // (-12 typed over +05 used to give +12: the minus was lost at the first digit)
            if (rw.note != kTableNoNote && digit == 0) { setNote (row, ch == '-' ? -std::abs (rw.note) : std::abs (rw.note)); negPending = ch == '-'; }
            else { negPending = ch == '-'; digit = 0; }
            return true;
        }
        if (ch < '0' || ch > '9') return false;
        const int d = (int) (ch - '0');
        if (digit == 0) { setNote (row, negPending ? -d : d); digit = 1; }
        else { const int a = std::abs (rw.note) * 10 + d; setNote (row, (negPending || rw.note < 0) ? -std::min (48, a) : std::min (48, a)); digit = 0; negPending = false; moveCursor (1, 0); }
        return true;
    }
    if (col == 1)
    {
        const int h = hexVal (up);
        if (h < 0) return false;
        if (digit == 0) { setVol (row, h << 4); digit = 1; }
        else { setVol (row, ((rw.vol == kTableNoVol ? 0 : rw.vol) & 0xF0) | h); digit = 0; moveCursor (1, 0); }
        return true;
    }
    const int which = col - 2;
    uint8_t& c = which == 0 ? rw.cmd : rw.cmd2;
    uint8_t& p = which == 0 ? rw.param : rw.param2;
    if (digit == 0)
    {
        const int cm = commandFromChar ((char) up);
        if (cm < 0) return false;
        setFx (row, which, (uint8_t) cm, tableStartValue (cm, proc.song.tableCommands2));
        digit = 1;
        return true;
    }
    const int h = hexVal (up);
    if (h < 0) return false;
    if (digit == 1) { setFx (row, which, c, (uint8_t) ((h << 4) | (p & 15))); digit = 2; }
    else { setFx (row, which, c, (uint8_t) ((p & 0xF0) | h)); digit = 0; moveCursor (1, 0); }
    return true;
}

bool TablePage::keyPressed (const juce::KeyPress& k)
{
    const auto code = k.getKeyCode();
    if (helpShowing()) return help->keyPressed (k);
    if (presetsShowing()) return browser->keyPressed (k);
    if (bankView() && listFocus)
    {
        // (Test Build 4) the bank list. Delete never deletes a table here (PB-002: Delete in a side list removes nothing):
        // DELETE is a button, with a question first
        if (code == juce::KeyPress::escapeKey) { play (false); if (onClose) onClose(); return true; }
        if (code == juce::KeyPress::upKey) { moveInList (-1); return true; }
        if (code == juce::KeyPress::downKey) { moveInList (1); return true; }
        if (code == juce::KeyPress::pageUpKey) { moveInList (-8); return true; }
        if (code == juce::KeyPress::pageDownKey) { moveInList (8); return true; }
        if (code == juce::KeyPress::homeKey) { if (! listed.empty()) selectBankSlot (listed.front()); return true; }
        if (code == juce::KeyPress::endKey) { if (! listed.empty()) selectBankSlot (listed.back()); return true; }
        if (code == juce::KeyPress::tabKey || code == juce::KeyPress::rightKey) { listFocus = false; repaint(); return true; }
        if (code == juce::KeyPress::spaceKey) { play (proc.player.uiPreviewTableRow() < 0); return true; }
        if (k.getModifiers().isCommandDown()) return false;
        if (code == juce::KeyPress::returnKey) return false;   // (RETURN: play / stop, as on every page)
        return true;   // (PB-010: a key the list doesn't use stops here - it never reaches the pattern or the SEQUENCE)
    }
    const auto& rw = table().rows[(size_t) row];
    if (code == juce::KeyPress::escapeKey)
    {
        if (bankView()) { listFocus = true; repaint(); return true; }   // (the bank: back to its list)
        play (false); if (onClose) onClose(); return true;
    }
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
    {
        const int d = code == juce::KeyPress::upKey ? 1 : -1;
        if (k.getModifiers().isShiftDown() || k.getModifiers().isAltDown())
        {
            const int step = k.getModifiers().isAltDown() ? 12 : 1;
            if (col == 0) setNote (row, (rw.note == kTableNoNote ? 0 : rw.note) + d * step);
            else if (col == 1) setVol (row, (rw.vol == kTableNoVol ? 0x40 : rw.vol) + d * step);
            return true;
        }
        moveCursor (-d, 0);
        return true;
    }
    if (code == juce::KeyPress::leftKey)
    {
        if (bankView() && col == 0) { listFocus = true; repaint(); return true; }
        moveCursor (0, -1); return true;
    }
    if (code == juce::KeyPress::rightKey || code == juce::KeyPress::tabKey) { moveCursor (0, k.getModifiers().isShiftDown() ? -1 : 1); return true; }
    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) { clearCell (row, col); digit = 0; moveCursor (1, 0); return true; }
    if (code == juce::KeyPress::spaceKey) { play (proc.player.uiPreviewTableRow() < 0); return true; }
    if (k.getModifiers().isCommandDown()) return false;
    if (k.getTextCharacter() == '?') { showHelp (true); return true; }
    return typeKey (k.getTextCharacter());
}
} // namespace prv::ui
