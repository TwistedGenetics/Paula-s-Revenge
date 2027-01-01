// Twisted Tracker - (PW.8 C) Help > Keyboard Shortcuts...: every key the app acts on, by what it does, over the window. A reference: nothing in
// it is ever run, and while it is up no key reaches the song - playing goes on. The list is the app's own key handlers' (PaulaEditor,
// PatternEditor and each page's keyPressed; the menu's commands in StandaloneApp) and README's Keys table; ui2_test (pw8Keys) holds the three
// together: every key of the Cmd+K palette and of the Keys table is here, and every key here is one its page takes.
#pragma once

#include "Board.h"
#include "CommandPalette.h"

namespace prv::ui
{
struct Shortcut
{
    const char* group;
    const char* keys;    // on a Mac ("CMD+SHIFT+S", several: " / "); on Windows CMD is CTRL
    const char* what;
    const char* where;   // "" anywhere, else the only place it does this
    const char* pc;      // Windows' own keys where they aren't that ("-": none there); nullptr: the same
};

inline const std::vector<Shortcut>& allShortcuts()
{
    static const char *T = "TRANSPORT", *P = "PATTERN EDITING", *S = "SEQUENCE AND BLOCKS", *I = "INSTRUMENTS", *M = "MIXER", *A = "MODULATION AND AUTOMATION", *N = "NAVIGATION", *F = "PROJECT AND FILES", *O = "OTHER";
    static const std::vector<Shortcut> all {
        { T, "SPACE", "Play / stop the block (from the loop's start when one is marked); EDIT stays as it is", "", nullptr },
        { T, "SHIFT+SPACE", "Play / stop the song", "", nullptr },
        { T, "RETURN", "Play and record the block (EDIT on); again: stop (EDIT off)", "", nullptr },
        { T, "SHIFT+RETURN", "Play and record the song", "", nullptr },
        { T, "CMD+RETURN", "Play the block from the cursor's line", "PATTERN", nullptr },
        { T, "CMD+L", "LOOP on / off", "", nullptr },
        { T, "CMD+[", "Loop: start at the cursor's line", "PATTERN", nullptr },
        { T, "CMD+]", "Loop: end at the cursor's line", "PATTERN", nullptr },
        { T, "CMD+ALT+DOWN", "Loop: move it on by its own length", "PATTERN", nullptr },
        { T, "CMD+ALT+UP", "Loop: move it back by its own length", "PATTERN", nullptr },
        { T, "CMD+ALT+RIGHT", "Loop: double its length", "PATTERN", nullptr },
        { T, "CMD+ALT+LEFT", "Loop: halve its length", "PATTERN", nullptr },
        { T, "CMD+F", "FOLLOW on / off: the view moves with playback", "", nullptr },
        { T, "CMD+R", "CAPTURE: what you just played goes into the pattern", "", nullptr },
        { T, "F2", "FILL while it is held", "", nullptr },
        { T, "SHIFT+F2", "FILL latched on / off", "", nullptr },

        { P, "ESC / \\", "EDIT mode on / off", "PATTERN", nullptr },
        { P, "Z - M", "Notes, the lower octave (S D G H J the sharps; , L . ; / go on upwards)", "PATTERN, INSTRUMENT PAGES", nullptr },
        { P, "Q - P", "Notes, the upper octave (2 3 5 6 7 9 0 the sharps)", "PATTERN, INSTRUMENT PAGES", nullptr },
        { P, "1 / `", "Note off", "NOTE COLUMN", nullptr },
        { P, "0 - F", "Type an instrument number, a command or its value", "NUMBER COLUMNS", nullptr },
        { P, "[ / ]", "Octave down / up", "", nullptr },
        { P, "- / =", "The previous / next instrument", "PATTERN", nullptr },
        { P, "DELETE", "Clear the highlight, or the field under the cursor", "PATTERN", "BACKSPACE / DELETE" },
        { P, "SHIFT+DELETE", "Remove the line (the track moves up)", "PATTERN", "SHIFT+BACKSPACE" },
        { P, "ALT+DELETE", "Insert a blank line (the track moves down)", "PATTERN", "ALT+BACKSPACE / INSERT" },
        { P, "CMD+C", "Copy the highlight, or the track", "PATTERN", nullptr },
        { P, "CMD+X", "Cut the highlight, or the track", "PATTERN", nullptr },
        { P, "CMD+V", "Paste", "PATTERN", nullptr },
        { P, "CMD+SHIFT+C", "Copy the whole block", "PATTERN", nullptr },
        { P, "CMD+SHIFT+X", "Cut the whole block", "PATTERN", nullptr },
        { P, "CMD+SHIFT+V", "Paste the whole block", "PATTERN", nullptr },
        { P, "CMD+A", "Highlight the whole block", "PATTERN", nullptr },
        { P, "CMD+UP / CMD+DOWN", "Transpose the highlighted notes, or the track, a semitone", "PATTERN", nullptr },
        { P, "CMD+SHIFT+UP / CMD+SHIFT+DOWN", "Transpose them an octave", "PATTERN", nullptr },
        { P, "SHIFT+UP / SHIFT+DOWN", "Highlight the instrument numbers or one effect column, line by line", "INSTRUMENT, FX COLUMNS", nullptr },
        { P, "UP / DOWN", "Step the highlighted instrument numbers", "NUMBERS HIGHLIGHTED", nullptr },
        { P, "CMD+I", "CHANGE INSTRUMENT... of the highlighted notes", "PATTERN", nullptr },
        { P, "CMD+SHIFT+F", "FILL...: every n lines, or FADE / ALTERNATE / RANDOM values", "PATTERN", nullptr },
        { P, "RETURN / R / ESC", "Write it / roll it again / leave it", "A FILL SHOWN", nullptr },
        { P, "CMD+J", "CONDITION... on the highlighted notes", "PATTERN", nullptr },
        { P, "CMD+SHIFT+U", "Mute / unmute the highlighted notes, or the one under the cursor", "PATTERN", nullptr },
        { P, "CMD+B", "BOUNCE the highlighted notes to a new instrument", "PATTERN", nullptr },
        { P, "CMD+SHIFT+B", "RESAMPLE the highlight, or the block", "PATTERN", nullptr },
        { P, "CMD+Z", "Undo", "", nullptr },
        { P, "CMD+SHIFT+Z / CMD+Y", "Redo", "", nullptr },

        { S, "CMD+C", "Copy the highlighted positions", "SEQUENCE, ARRANGER", nullptr },
        { S, "CMD+X", "Cut the highlighted positions", "SEQUENCE, ARRANGER", nullptr },
        { S, "CMD+V", "Paste positions", "SEQUENCE, ARRANGER", nullptr },
        { S, "CMD+SHIFT+V", "Paste into the block", "SEQUENCE, ARRANGER", nullptr },
        { S, "CMD+D", "Duplicate the highlighted positions", "SEQUENCE, ARRANGER", nullptr },
        { S, "CMD+SHIFT+D", "CLONE IN PLACE: the position gets its own copy of its block", "", nullptr },
        { S, "CMD+A", "Highlight every position", "SEQUENCE, ARRANGER", nullptr },
        { S, "DELETE", "Take the highlighted positions out of the song (their blocks are kept)", "SEQUENCE, ARRANGER", "BACKSPACE / DELETE" },
        { S, "ALT+UP / ALT+DOWN", "Move the song position up / down", "PATTERN", nullptr },
        { S, "ALT+LEFT / ALT+RIGHT", "Move the highlighted clips", "ARRANGER", nullptr },
        { S, "LEFT / RIGHT", "The clip before / after (SHIFT: highlight on to it)", "ARRANGER", nullptr },
        { S, "UP / DOWN", "The position before / after (SHIFT: highlight on to it)", "SEQUENCE", nullptr },
        { S, "PAGE UP / PAGE DOWN / HOME / END", "A list's height on; the first / last position", "SEQUENCE", nullptr },
        { S, "CMD+R", "Name the position's block", "SEQUENCE, BLOCK", nullptr },
        { S, "UP / DOWN", "The block before / after", "BLOCK", nullptr },
        { S, "CMD+C / CMD+X / CMD+V", "Copy / cut / paste the block", "BLOCK", nullptr },
        { S, "DELETE", "Delete the block (it asks first)", "BLOCK", "BACKSPACE / DELETE" },
        { S, "RETURN / ESC", "Back to the pattern", "SIDE SECTIONS", nullptr },

        { I, "UP / DOWN", "The instrument before / after", "INSTRUMENTS LIST", nullptr },
        { I, "PAGE UP / PAGE DOWN", "A list's height on", "INSTRUMENTS LIST", nullptr },
        { I, "HOME / END", "The first / last instrument", "INSTRUMENTS LIST", nullptr },
        { I, "NOTE KEYS", "Play the selected instrument (nothing is written)", "INSTRUMENTS LIST", nullptr },
        { I, "CMD+C / CMD+X / CMD+V", "Copy / cut / paste the instrument, its effects and modulation", "INSTRUMENTS LIST", nullptr },
        { I, "CMD+R", "Rename the instrument", "INSTRUMENTS LIST", nullptr },
        { I, "DELETE", "Clear the instrument (it asks first)", "INSTRUMENTS LIST", "BACKSPACE / DELETE" },
        { I, "CMD+SHIFT+I", "Solo the selected instrument (again: off)", "", nullptr },
        { I, "F4", "HOLD KEYS on / off: notes stay on until played again", "", nullptr },
        { I, "TAB / SHIFT+TAB", "EDIT, EQ / FX, PARAMS, the pattern, and round again", "INSTRUMENT PAGES", nullptr },
        { I, "SPACE", "Play / stop the sample", "SAMPLE EDITOR", nullptr },
        { I, "CMD+C / CMD+X / CMD+V", "Copy / cut / paste the sample's highlight", "SAMPLE EDITOR", nullptr },
        { I, "CMD+D", "Copy the sample's highlight to a new instrument (the original stays)", "SAMPLE EDITOR", nullptr },
        { I, "CMD+A", "Highlight the whole sample", "SAMPLE EDITOR", nullptr },
        { I, "DELETE", "Delete the sample's highlight", "SAMPLE EDITOR", "BACKSPACE / DELETE" },
        { I, "UP / DOWN", "Zoom in / out", "SAMPLE EDITOR", nullptr },
        { I, "LEFT / RIGHT", "Move along the sample", "SAMPLE EDITOR", nullptr },
        { I, "R", "Record / stop", "SAMPLE (RECORDING)", nullptr },
        { I, "M", "Hear the input", "SAMPLE (RECORDING)", nullptr },
        { I, "RETURN", "Keep the take", "SAMPLE (RECORDING)", nullptr },
        { I, "DELETE", "Throw the take away and go again", "SAMPLE (RECORDING)", "BACKSPACE / DELETE" },
        { I, "LEFT / RIGHT", "Nudge the picked slice marker (SHIFT: further)", "BREAK LAB", nullptr },
        { I, "UP / DOWN", "Pick the slice before / after", "BREAK LAB", nullptr },
        { I, "SPACE", "Hear the pattern preview / stop it, with the song stopped", "BREAK LAB", nullptr },
        { I, "DELETE", "Remove the picked slice marker", "BREAK LAB", "BACKSPACE / DELETE" },
        { I, "SPACE", "Play / stop the pattern shown, with the song stopped", "DRUM LAB", nullptr },
        { I, "1 - 8", "Show a pattern (while one plays: play it)", "DRUM LAB", nullptr },
        { I, "DELETE", "Clear the step picked", "DRUM LAB", "BACKSPACE / DELETE" },
        { I, "SPACE", "Hear the table / stop it", "TABLE", nullptr },
        { I, "SHIFT+UP / SHIFT+DOWN", "The step's note or volume up / down (ALT: a dozen at a time)", "TABLE", nullptr },
        { I, "DELETE", "Clear the step's field", "TABLE", "BACKSPACE / DELETE" },
        { I, "?", "TABLE's own help", "TABLE", nullptr },

        { M, "CMD+SHIFT+M", "Mute the cursor's track (again: off)", "", nullptr },
        { M, "CMD+SHIFT+O", "Solo the cursor's track (again: off)", "", nullptr },
        { M, "LEFT / RIGHT", "The insert or channel before / after", "FX, EQ PAGES", nullptr },
        { M, "RETURN", "Load an effect into the empty insert picked", "FX PAGES", nullptr },
        { M, "DELETE", "Remove the picked EQ point", "EQ PAGES", "BACKSPACE / DELETE" },
        { M, "ESC", "Back; from the mixer: close it", "MIXER, FX, EQ PAGES", nullptr },

        { A, "CMD+ALT+A", "AUTOMATION for the last control moved...", "", nullptr },
        { A, "CMD+SHIFT+2", "The MODULATION page", "", nullptr },
        { A, "UP / DOWN", "The control before / after", "AUTOMATION", nullptr },
        { A, "DELETE", "Remove the picked point", "AUTOMATION", "DELETE" },
        { A, "UP / DOWN", "Scroll the matrix", "MODULATION", nullptr },
        { A, "ESC", "Stop learning (LEARN)", "", nullptr },

        { N, "UP / DOWN", "Move a line (SHIFT: four)", "PATTERN", nullptr },
        { N, "LEFT / RIGHT", "Move a column", "PATTERN", nullptr },
        { N, "SHIFT+LEFT / SHIFT+RIGHT", "Move a track", "PATTERN", nullptr },
        { N, "TAB / SHIFT+TAB", "The next / previous track", "PATTERN", nullptr },
        { N, "ALT+LEFT / ALT+RIGHT", "The tracks before / after (1-8, 9-16): the cursor keeps its line and column", "PATTERN", nullptr },
        { N, "ALT+SHIFT+LEFT / ALT+SHIFT+RIGHT", "The part of the block before / after (VIEW 1/2, 1/4, 1/8); else 16 lines", "PATTERN", nullptr },
        { N, "PAGE UP / PAGE DOWN", "The same (on a MacBook: FN+UP / FN+DOWN)", "PATTERN", nullptr },
        { N, "CMD+ALT+1", "VIEW FULL: the whole block", "PATTERN", nullptr },
        { N, "CMD+ALT+2", "VIEW 1/2: half the block to a page", "PATTERN", nullptr },
        { N, "CMD+ALT+3", "VIEW 1/4: a quarter to a page", "PATTERN", nullptr },
        { N, "CMD+ALT+4", "VIEW 1/8: an eighth to a page", "PATTERN", nullptr },
        { N, "HOME / END", "The first / last line", "PATTERN", nullptr },
        { N, "CMD+1", "The pattern", "", nullptr },
        { N, "CMD+2", "The mixer", "", nullptr },
        { N, "CMD+3", "CHORDS", "", nullptr },
        { N, "CMD+4", "SAMPLE: record audio into the instrument", "", nullptr },
        { N, "CMD+5", "INTERNET RADIO", "", nullptr },
        { N, "CMD+6", "BREAK LAB", "", nullptr },
        { N, "CMD+7", "LIVE MODE", "", nullptr },
        { N, "CMD+8", "VISUALS", "", nullptr },
        { N, "CMD+9", "The instrument's TABLE", "", nullptr },
        { N, "CMD+0", "ARRANGER over the pattern on / off", "", nullptr },
        { N, "ESC", "Close the page that is open", "PAGES", nullptr },

        { F, "CMD+N", "New song (it asks first)", "", nullptr },
        { F, "CMD+O", "Load a song", "", nullptr },
        { F, "CMD+S", "Save", "", nullptr },
        { F, "CMD+SHIFT+S", "Save as", "", nullptr },
        { F, "UP / DOWN", "The project before / after", "LOAD WINDOW", nullptr },
        { F, "RETURN", "Open the project picked", "LOAD WINDOW", nullptr },
        { F, "ESC", "Close it", "LOAD WINDOW", nullptr },
        { F, "UP / DOWN", "The file before / after (PAGE UP / DOWN, HOME, END: further)", "FILE BROWSER", nullptr },
        { F, "LEFT / RIGHT", "The folder above / into the folder", "FILE BROWSER", nullptr },
        { F, "SPACE", "Hear the file", "FILE BROWSER", nullptr },
        { F, "RETURN", "Load it", "FILE BROWSER", nullptr },

        { O, "CMD+K", "All Commands: find anything by name or key, and do it", "", nullptr },
        { O, "F1 / CMD+/", "HELP", "", nullptr },
        { O, "RETURN / CMD+G", "The next match (SHIFT: the one before)", "HELP", nullptr },
        { O, "CMD+,", "Audio / MIDI Settings", "", nullptr },
        { O, "CTRL+CMD+F", "Full screen", "", "F11" },
        { O, "CMD+Q", "Quit", "", "-" },
        { O, "1 - V", "The sixteen pads (1 2 3 4, Q W E R, A S D F, Z X C V)", "LIVE MODE", nullptr },
        { O, "5 6 7 8 / T G B", "The performance effects, while held", "LIVE MODE", nullptr },
        { O, "TAB", "The next scene", "VISUALS", nullptr },
        { O, "UP / DOWN", "The chord before / after (SHIFT: the slot)", "CHORDS", nullptr },
        { O, "SPACE", "Hear the chord", "CHORDS", nullptr },
        { O, "RETURN", "Put the chord into the slot", "CHORDS", nullptr },
        { O, "DELETE", "Clear the slot", "CHORDS", "DELETE" },
        { O, "UP / DOWN", "The station before / after", "RADIO", nullptr },
        { O, "RETURN", "Search, or play the station picked", "RADIO", nullptr },
        { O, "SPACE", "Hear the preset picked", "PRESET BROWSERS", nullptr },
        { O, "RETURN", "Load the one picked", "PRESET, EFFECT LISTS", nullptr },
    };
    return all;
}
inline juce::String shortcutKeys (const Shortcut& s, bool mac)
{
    if (! mac && s.pc != nullptr) return s.pc == std::string ("-") ? juce::String() : juce::String (s.pc);
    const juce::String k (juce::CharPointer_UTF8 (s.keys)); return mac ? k : k.replace ("CMD+", "CTRL+");
}

class ShortcutSheet : public juce::Component
{
public:
    ShortcutSheet() : list (*this)
    {
        setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true);
        search.setMultiLine (false); search.setSelectAllWhenFocused (false); search.onTextChange = [this] { filter(); }; search.onEscapeKey = [this] { escape(); }; search.onReturnKey = [] {};
        addAndMakeVisible (search);
        view.setViewedComponent (&list, false); view.setScrollBarsShown (true, false); view.setWantsKeyboardFocus (false); addAndMakeVisible (view);
        closeBtn.getProperties().set ("prvModern", true); closeBtn.setWantsKeyboardFocus (false); closeBtn.onClick = [this] { close(); }; addAndMakeVisible (closeBtn);
        setVisible (false);
    }
    void open (juce::Component& parent)
    {
        if (! isVisible()) before = juce::Component::getCurrentlyFocusedComponent();
        if (getParentComponent() != &parent) parent.addChildComponent (this);
        setBounds (parent.getLocalBounds()); setVisible (true); toFront (false);
        search.setText ({}, false); filter(); resized(); search.grabKeyboardFocus();
    }
    void close()
    {
        if (! isVisible()) return;
        auto* back = before.getComponent(); before = nullptr;
        if (back != nullptr && back != this && ! isParentOf (back) && back->isShowing()) back->grabKeyboardFocus();
        else if (auto* p = getParentComponent()) p->grabKeyboardFocus();
        setVisible (false);
    }
    void setQuery (const juce::String& q) { search.setText (q, false); filter(); }
    const std::vector<const Shortcut*>& shown() const { return rows; }
    juce::TextEditor search;
    PixButton closeBtn { "CLOSE" };

    // how well a row answers: its keys as typed ("space", "cmd s", "ctrl+k"), else every word in what it does, where, or its group
    static int score (const Shortcut& s, const juce::String& query)
    {
        const auto q = query.trim(); if (q.isEmpty()) return 1;
        int best = 0;
        for (bool mac : { true, false })
        {
            juce::StringArray each; each.addTokens (shortcutKeys (s, mac).replace (" / ", "\n"), "\n", {});
            for (const auto& k : each) { best = std::max (best, CommandPalette::keyScore (k, q)); if (k.equalsIgnoreCase (q)) best = std::max (best, 3000); if (k.replace ("+", " ").equalsIgnoreCase (q.replace ("+", " "))) best = std::max (best, 3000); }
        }
        const auto all = (juce::String (s.what) + " " + s.where + " " + s.group).toUpperCase(); bool every = true;
        juce::StringArray words; words.addTokens (q.toUpperCase(), " ", {}); words.removeEmptyStrings();
        for (const auto& w : words) every = every && all.contains (w);
        return std::max (best, every ? 500 : 0);
    }

    void paint (juce::Graphics& g) override
    {
        namespace P = modern::polar; const auto& T = modern::live();
        g.fillAll (pc (0x99070d16));
        g.setGradientFill (juce::ColourGradient (P::col::of (0x29333e), box.getX(), box.getY(), P::col::of (0x1d2630), box.getX(), box.getBottom(), false)); g.fillRoundedRectangle (box, T.s (6));
        g.setColour (P::col::of (0x538593)); g.drawRoundedRectangle (box.reduced (0.5f), T.s (6), 1.0f);
        g.setColour (boardcol::cyan); g.setFont (T.label (P::css (19))); g.drawText ("KEYBOARD SHORTCUTS", titleArea, juce::Justification::centredLeft, true);
        P::field (g, search.getBounds().toFloat().expanded (T.s (1)), T, search.hasKeyboardFocus (true));
        if (search.isEmpty()) { g.setColour (P::col::of (0x8b9cab)); g.setFont (T.label (P::css (15))); g.drawText ("SEARCH: WHAT IT DOES, OR ITS KEYS (SPACE, SHIFT+SPACE, CMD S)", search.getBounds().toFloat().withTrimmedLeft (T.s (11)), juce::Justification::centredLeft, true); }
        g.setColour (P::col::of (0x151c25)); g.fillRoundedRectangle (listArea, T.s (4)); g.setColour (P::col::of (0x3b4e5b)); g.drawRoundedRectangle (listArea.reduced (0.5f), T.s (4), 1.0f);
        if (rows.empty()) { g.setColour (boardcol::soft); g.setFont (T.label (P::css (16))); g.drawText ("NOTHING BY THAT NAME OR KEY", listArea, juce::Justification::centred, true); }
        g.setColour (P::col::of (0xa5b6c4)); g.setFont (T.label (P::css (13)));
        g.drawText (juce::String ((int) rows.size()) + (rows.size() == 1 ? " SHORTCUT" : " SHORTCUTS") + juce::String::fromUTF8 (" \xc2\xb7 A PLACE IN AMBER: ONLY THERE \xc2\xb7 A REFERENCE - NOTHING HERE IS RUN"), footArea, juce::Justification::centredLeft, true);
    }
    void paintOverChildren (juce::Graphics&) override {}
    void resized() override
    {
        namespace P = modern::polar; const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); };
        box = getLocalBounds().toFloat().withSizeKeepingCentre (std::min (S (980), (float) getWidth() - S (28)), std::min (S (760), (float) getHeight() - S (36)));
        auto r = box.reduced (S (14), S (11));
        auto top = r.removeFromTop (S (32)); const float cw = (float) P::keyW (T, "CLOSE", 14); closeBtn.getProperties().set ("prvTextH", P::css (14)); closeBtn.setBounds (top.removeFromRight (cw).toNearestInt()); titleArea = top; r.removeFromTop (S (8));
        search.setBounds (r.removeFromTop (S (36)).toNearestInt()); r.removeFromTop (S (8));
        search.applyFontToAllText (T.label (P::css (16))); search.setFont (T.label (P::css (16))); search.setIndents ((int) S (10), (int) S (8));
        for (auto id : { juce::TextEditor::backgroundColourId, juce::TextEditor::outlineColourId, juce::TextEditor::focusedOutlineColourId }) search.setColour (id, juce::Colours::transparentBlack);
        search.setColour (juce::TextEditor::textColourId, boardcol::text); search.applyColourToAllText (boardcol::text); search.setColour (juce::CaretComponent::caretColourId, boardcol::cyan);
        footArea = r.removeFromBottom (S (22)); r.removeFromBottom (S (5)); listArea = r; view.setBounds (r.reduced (1.5f).toNearestInt()); view.setScrollBarThickness ((int) S (11));
        list.setSize (view.getWidth() - view.getScrollBarThickness(), list.fit());
    }
    // (nothing gets past it: neither the window's shortcuts nor the pattern's keys - and none of the reference's own rows is ever run)
    bool keyPressed (const juce::KeyPress& k) override
    {
        const int code = k.getKeyCode(), row = list.rowH();
        auto by = [&] (int d) { view.setViewPosition (0, view.getViewPositionY() + d); };
        if (code == juce::KeyPress::escapeKey) escape();
        else if (code == juce::KeyPress::upKey) by (-row); else if (code == juce::KeyPress::downKey) by (row);
        else if (code == juce::KeyPress::pageUpKey) by (row - view.getHeight()); else if (code == juce::KeyPress::pageDownKey) by (view.getHeight() - row);
        return true;
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! box.contains (e.position)) close(); }

private:
    void escape() { if (search.isEmpty()) close(); else setQuery ({}); }
    void filter()
    {
        std::vector<std::pair<int, const Shortcut*>> hit; int most = 0;
        for (const auto& s : allShortcuts()) if (const int n = score (s, search.getText()); n > 0) { hit.push_back ({ n, &s }); most = std::max (most, n); }
        // (keys typed exactly: those alone, not everything with one of their words in it)
        rows.clear(); for (const auto& h : hit) if (most < 1500 || h.first >= 700) rows.push_back (h.second);
        list.setSize (std::max (10, view.getWidth() - view.getScrollBarThickness()), list.fit()); view.setViewPosition (0, 0); list.repaint(); repaint();
    }
    struct List : juce::Component
    {
        explicit List (ShortcutSheet& s) : sheet (s) { setInterceptsMouseClicks (false, false); }
        ShortcutSheet& sheet;
        int rowH() const { return modern::live().si (31); }
        int headH() const { return modern::live().si (33); }
        int fit() const { int h = 0; const char* g = nullptr; for (auto* r : sheet.rows) { if (r->group != g) h += headH(); g = r->group; h += rowH(); } return std::max (1, h); }
        void keysAt (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool mine)
        {
            // each key a cap: "CMD" "S"; " / " between two ways
            namespace P = modern::polar; const auto& T = modern::live();
            if (t.isEmpty()) { g.setColour (P::col::of (0x7e8e9c)); g.setFont (T.label (P::css (13))); g.drawText ("FROM THE MENU", r, juce::Justification::centredLeft, true); return; }
            juce::StringArray caps; juce::StringArray ways; ways.addTokens (t.replace (" / ", "\n"), "\n", {});
            for (int w = 0; w < ways.size(); ++w) { if (w > 0) caps.add ("\n"); auto one = ways[w]; if (one.length() > 1) { juce::StringArray p; p.addTokens (one, "+", {}); for (auto& x : p) if (x.isNotEmpty()) caps.add (x); } else caps.add (one); }
            float css = 13; auto width = [&] { float w = 0; for (const auto& c : caps) w += c == "\n" ? T.s (13) : std::max (T.s (22), P::wordsW (T, c, css) + T.s (12)) + T.s (3); return w; };
            while (width() > r.getWidth() && css > 9) css -= 0.5f;
            float x = r.getX();
            for (const auto& c : caps)
            {
                if (c == "\n") { g.setColour (P::col::of (0x8b9cab)); g.setFont (T.label (P::css (css))); g.drawText ("/", juce::Rectangle<float> (x, r.getY(), T.s (10), r.getHeight()), juce::Justification::centred, false); x += T.s (13); continue; }
                const float w = std::max (T.s (22), P::wordsW (T, c, css) + T.s (12)); const auto k = juce::Rectangle<float> (x, r.getY(), w, r.getHeight()).reduced (0, T.s (4));
                g.setGradientFill (juce::ColourGradient (P::col::of (0x3a4a56), 0, k.getY(), P::col::of (0x232e38), 0, k.getBottom(), false)); g.fillRoundedRectangle (k, T.s (3)); g.setColour (P::col::of (mine ? 0x5c7787 : 0x465763)); g.drawRoundedRectangle (k.reduced (0.5f), T.s (3), 1.0f);
                g.setColour (mine ? P::col::of (0xe9f6fc) : P::col::of (0xa9b8c4)); g.setFont (T.label (P::css (css))); g.drawText (c, k, juce::Justification::centred, false); x += w + T.s (3);
            }
        }
        void paint (juce::Graphics& g) override
        {
            namespace P = modern::polar; const auto& T = modern::live();
           #if JUCE_MAC
            const bool mac = true;
           #else
            #endif
            const auto clip = g.getClipBounds(); int y = 0; const char* group = nullptr; const float w = (float) getWidth(), k1 = w * 0.50f, k2 = w * 0.755f;
            for (auto* s : sheet.rows)
            {
                if (s->group != group)
                {
                    group = s->group; const juce::Rectangle<int> h (0, y, getWidth(), headH()); y += headH();
                    if (h.intersects (clip))
                    {
                        g.setColour (P::col::of (0x27333e)); g.fillRect (h); const auto f = h.toFloat();
                        g.setColour (boardcol::cyan); g.setFont (T.label (P::css (16))); g.drawText (group, f.withTrimmedLeft (T.s (11)).withRight (k1), juce::Justification::centredLeft, true);
                        g.setFont (T.label (P::css (13))); for (bool m : { true, false }) { g.setColour (m == false ? boardcol::text : P::col::of (0x8b9cab)); g.drawText (m ? "MAC" : "WINDOWS", f.withLeft (m ? k1 : k2), juce::Justification::centredLeft, true); }
                    }
                }
                const juce::Rectangle<int> r (0, y, getWidth(), rowH()); y += rowH();
                if (! r.intersects (clip)) continue;
                const auto f = r.toFloat(); auto a = f.withTrimmedLeft (T.s (11)).withRight (k1 - T.s (8));
                if (*s->where != 0) { const float ww = std::min (a.getWidth() * 0.42f, P::wordsW (T, s->where, 11) + T.s (4)); g.setColour (P::col::of (0xf3c06b)); g.setFont (T.label (P::css (11))); g.drawFittedText (s->where, a.removeFromRight (ww).toNearestInt(), juce::Justification::centredRight, 2, 0.8f); a.removeFromRight (T.s (6)); }
                g.setColour (boardcol::text); const float tw = P::wordsW (T, s->what, 14.5f); g.setFont (T.label (P::css (tw > a.getWidth() ? 12.5f : 14.5f))); g.drawFittedText (s->what, a.toNearestInt(), juce::Justification::centredLeft, 2, 0.8f);
                keysAt (g, f.withLeft (k1).withRight (k2 - T.s (6)), shortcutKeys (*s, true), false); keysAt (g, f.withLeft (k2).withRight (w - T.s (4)), shortcutKeys (*s, false), true);
                g.setColour (P::col::of (0x28343e)); g.fillRect (f.withTop (f.getBottom() - 1.0f));
            }
        }
    } list;
    juce::Viewport view;
    std::vector<const Shortcut*> rows;
    juce::Rectangle<float> box, titleArea, listArea, footArea;
    juce::Component::SafePointer<juce::Component> before;
};
} // namespace prv::ui
