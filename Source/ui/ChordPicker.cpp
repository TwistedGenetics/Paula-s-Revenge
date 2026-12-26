// Paula's Revenge - right-click chord list for the pattern
#include "ChordPicker.h"
#include "modern/PolarPage.h"
#include "ChordColours.h"

namespace prv::ui
{
ChordPicker::ChordPicker()
{
    setAlwaysOnTop (true);
    setWantsKeyboardFocus (true);
    list.getNumRows = [this] { return rows(); };
    list.getRowText = [this] (int r) { return rowText (r); };
    list.isRowDim = [this] (int r) { return r >= (int) slotRows.size(); };
    list.onClick = [this] (int r, const juce::MouseEvent&) { pick (r); };
    list.onHover = [this] (int r) { if (r >= 0 && r != list.selected) { list.selected = r; list.repaint(); hear (r); } };
    list.getRowStripe = [this] (int r) { return r >= 0 && r < (int) colours.size() ? chordColours::colour (colours[(size_t) r]) : juce::Colours::transparentBlack; };
    addAndMakeVisible (list);
    list.paintPolarRow = [this] (juce::Graphics& g, int r, juce::Rectangle<float> rr)
    {
        namespace P = modern::polar; const auto& T = modern::live(); const bool on = r == list.selected;
        if (r >= (int) slotRows.size()) { P::cell (g, rr, T, rowText (r).trim(), 0.065f, 1.0f, P::col::of (0x9fb4c4)); return; }
        const auto c = r < (int) colours.size() ? chordColours::colour (colours[(size_t) r]) : juce::Colours::transparentBlack; if (! c.isTransparent()) { g.setColour (c); g.fillRect (rr.withWidth (T.s (3))); }
        const auto& row = rowsAt[(size_t) r]; const auto mono = T.mono (P::css (14));
        g.setFont (mono); g.setColour (on ? P::col::value : P::col::of (0xb5c5d1)); g.drawText (juce::String::toHexString (slotRows[(size_t) r]).toUpperCase().paddedLeft ('0', 2), rr.withTrimmedLeft (T.s (11)), juce::Justification::centredLeft);
        P::cell (g, rr, T, row.name, 0.065f, 0.32f, T.text);
        g.setFont (mono); g.setColour (T.text); g.drawText (row.notes, rr.withTrimmedLeft (rr.getWidth() * 0.32f + T.s (8)).withRight (rr.getX() + rr.getWidth() * 0.78f), juce::Justification::centredLeft, true);
        P::cell (g, rr, T, row.note, 0.79f, 1.0f, P::col::of (0xc4d1db));
    };
    cmdBtn.onClick = [this] { if (onCommands) onCommands(); };
    addChildComponent (cmdBtn);
    editBtn.onClick = [this] { if (onEdit) onEdit(); };
    cancelBtn.onClick = [this] { if (onCancel) onCancel(); };
    addAndMakeVisible (editBtn);
    addAndMakeVisible (cancelBtn);
}

void ChordPicker::open (const ChordTable& table, int currentSlot)
{
    slotRows.clear();
    texts.clear(); rowsAt.clear();
    colours.clear();
    for (int i = 1; i < kChordSlots; ++i)
    {
        const auto& d = table[(size_t) i];
        if (d.empty()) continue;
        slotRows.push_back (i);
        colours.push_back (d.colour);
        // fixed columns: SLOT, NAME (shortened with ..), the intervals, NOTE
        rowsAt.push_back ({ juce::String (d.name), juce::String (notesText (d)), juce::String (d.note) });
        juce::String nm (d.name);
        if (nm.length() > 14) nm = nm.substring (0, 12) + "..";
        juce::String iv (notesText (d));
        if (iv.length() > 26) iv = iv.substring (0, 24) + "..";
        texts.push_back (juce::String::toHexString (i).toUpperCase().paddedLeft ('0', 2) + "  " + nm.paddedRight (' ', 15) + iv.paddedRight (' ', 27) + juce::String (d.note));
    }
    list.selected = 0;
    for (int r = 0; r < (int) slotRows.size(); ++r) if (slotRows[(size_t) r] == currentSlot) list.selected = r;
    typed = {};
    setVisible (true);
    toFront (true);
    list.ensureVisible (list.selected);
    grabKeyboardFocus();
    repaint();
}

juce::String ChordPicker::rowText (int row) const
{
    if (row >= 0 && row < (int) texts.size()) return texts[(size_t) row];
    if (row == (int) texts.size()) return "    EDIT CHORDS... (THE TABLE, THE GLOBAL SET, THE DATABASE)";
    return "    EFFECT COMMANDS... (THE USUAL LIST)";
}

void ChordPicker::pick (int row)
{
    if (row >= 0 && row < (int) slotRows.size()) { if (onPick) onPick (slotRows[(size_t) row]); }
    else if (row == (int) slotRows.size()) { if (onEdit) onEdit(); }
    else if (row == (int) slotRows.size() + 1) { if (onCommands) onCommands(); }
}

bool ChordPicker::pol() const { return PixelFont::polar && modern::live().polar(); }
juce::Rectangle<float> ChordPicker::window() const { return pol() ? modern::polar::dialog (getLocalBounds().toFloat(), modern::live()).box : getLocalBounds().toFloat(); }

void ChordPicker::paint (juce::Graphics& g)
{
    if (pol())
    {
        namespace P = modern::polar; const auto& T = modern::live(); const auto d = P::dialog (getLocalBounds().toFloat(), T); const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
        P::paintDialog (g, d, T, juce::String::fromUTF8 ("CHORD \xe2\x80\x94 PICK A SLOT"), "  #XY PLAYS SLOT XY", place, juce::String::fromUTF8 ("\xe2\x86\x91 \xe2\x86\x93 SELECT") + dot + "TYPE SLOT NUMBER" + dot + "ENTER TO INSERT");
        const auto lb = list.getBounds().toFloat(); P::pane (g, d.body, T);
        P::tableHead (g, { d.body.getX() + 1, d.body.getY() + 1, d.body.getWidth() - 2, T.s (33) }, T, { { "SLOT", 0.0f }, { "CHORD", 0.065f }, { "SEMITONE INTERVALS", 0.32f }, { "NOTE", 0.79f } });
        juce::ignoreUnused (lb); return;
    }
    Theme::panelBox (g, getLocalBounds().toFloat(), "CHORD - PICK A SLOT (#XY PLAYS SLOT XY)");
}

void ChordPicker::resized()
{
    cmdBtn.setVisible (pol());
    if (pol())
    {
        namespace P = modern::polar; const auto& T = modern::live(); const auto d = P::dialog (getLocalBounds().toFloat(), T); list.polarRowH = 34;
        list.setBounds (d.body.toNearestInt().withTrimmedTop (T.si (36)).reduced (T.si (4), 0).withTrimmedBottom (T.si (4)));
        auto foot = d.foot.toNearestInt().withSizeKeepingCentre (d.foot.toNearestInt().getWidth() - T.si (26), T.si (34));
        for (auto* b : { &cancelBtn, &editBtn, &cmdBtn }) { b->setBounds (foot.removeFromRight (P::keyW (T, b->getButtonText()) + T.si (10))); foot.removeFromRight (T.si (8)); }
        return;
    }
    const float px = Theme::px;
    auto r = getLocalBounds().reduced ((int) (px * 2));
    r.removeFromTop ((int) (PixelFont::textHeight (px) + px * 2));
    const int rowH = (int) (px * 11);
    auto bottom = r.removeFromBottom (rowH);
    cancelBtn.setBounds (bottom.removeFromRight ((int) (px * 6 * 12 + px * 4)));
    bottom.removeFromRight ((int) px * 2);
    editBtn.setBounds (bottom.removeFromRight ((int) (px * 6 * 14 + px * 4)));
    r.removeFromBottom ((int) px);
    list.setBounds (r);
}

bool ChordPicker::keyPressed (const juce::KeyPress& k)
{
    const int n = rows();
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::escapeKey) { if (onCancel) onCancel(); return true; }
    if (code == juce::KeyPress::returnKey) { pick (list.selected); return true; }
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
    {
        list.selected = juce::jlimit (0, n - 1, list.selected + (code == juce::KeyPress::upKey ? -1 : 1));
        list.ensureVisible (list.selected);
        list.repaint();
        hear (list.selected);
        return true;
    }
    // two hex digits jump to that slot
    const auto ch = juce::CharacterFunctions::toUpperCase (k.getTextCharacter());
    if ((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'F'))
    {
        typed = (typed + juce::String::charToString (ch)).getLastCharacters (2);
        const int want = typed.getHexValue32();
        for (int r = 0; r < (int) slotRows.size(); ++r)
            if (slotRows[(size_t) r] == want || (typed.length() == 1 && (slotRows[(size_t) r] >> 4) == want))
            { list.selected = r; list.ensureVisible (r); list.repaint(); hear (r); break; }
        return true;
    }
    return true;   // (the list keeps the keyboard while it's open)
}

void ChordPicker::hear (int row)
{
    const int slot = slotAt (row);
    if (! audition || ! onAudition || slot == auditioned) return;
    auditioned = slot;
    onAudition (slot > 0 ? slot : 0);
    if (slot > 0) startTimer (900); else stopTimer();
}

void ChordPicker::timerCallback()
{
    stopTimer();
    if (onAudition) onAudition (0);
    auditioned = -1;
}
} // namespace prv::ui
