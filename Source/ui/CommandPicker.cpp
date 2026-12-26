// Paula's Revenge - right-click EFFECT COMMANDS (mock-up B): the list, and a how-to card for the command picked
#include "CommandPicker.h"
#include "modern/PolarPage.h"

namespace prv::ui
{
namespace
{
    // the digits' colour: yellow on a dark panel, a deep amber on a light one (always readable)
    juce::Colour digitColour() { return Theme::panel.getPerceivedBrightness() < 0.5f ? juce::Colour (0xfff2c14e) : juce::Colour (0xff7a4a00); }
    juce::String afterDash (const std::string& label)
    {
        const juce::String l (label);
        return l.contains (" - ") ? l.fromFirstOccurrenceOf (" - ", false, false) : l;
    }
    juce::String hex2 (int v) { return juce::String::toHexString (v & 0xFF).toUpperCase().paddedLeft ('0', 2); }
}

CommandPicker::CommandPicker()
{
    setAlwaysOnTop (true);   // (PW.7: over the whole app - the navigation keys too)
    setWantsKeyboardFocus (true);
    list.getNumRows = [this] { return (int) cmds().size(); };
    list.getRowText = [this] (int r) { return rowTextFor (r); };
    list.paintPolarRow = [this] (juce::Graphics& g, int r, juce::Rectangle<float> rr)
    {
        namespace P = modern::polar; const auto& T = modern::live(); if (r < 0 || r >= (int) cmds().size()) return;
        const auto t = rowTextFor (r).trim(); const bool on = r == list.selected;
        g.setFont (T.mono (P::css (14))); g.setColour (on ? P::col::value : P::col::of (0xb5c5d1)); g.drawText (t.upToFirstOccurrenceOf (" ", false, false), rr.withTrimmedLeft (T.s (10)), juce::Justification::centredLeft);
        g.setFont (T.label (P::css (13.5f))); g.setColour (T.text); g.drawText (t.fromFirstOccurrenceOf (" ", false, false).trim(), rr.withTrimmedLeft (T.s (66)), juce::Justification::centredLeft, true);
    };
    list.onClick = [this] (int r, const juce::MouseEvent&)
    {
        // # CHORD goes straight to the chord list (its value is a chord, picked there)
        if (r >= 0 && r < (int) cmds().size() && cmds()[(size_t) r].cmd == kCmdChord) { pick (r); return; }
        select (r);
        grabKeyboardFocus();
    };
    list.onDoubleClick = [this] (int r) { pick (r); };
    addAndMakeVisible (list);
    insertBtn.onClick = [this] { insert(); };
    cancelBtn.onClick = [this] { if (onCancel) onCancel(); };
    addAndMakeVisible (insertBtn);
    addAndMakeVisible (cancelBtn);
    clearBtn.onClick = [this] { if (onClear) onClear(); };
    addChildComponent (clearBtn);   // (shown only where onClear is set: the TABLE page)
    matchBtn.onClick = [this] { if (onSelectMatching) onSelectMatching(); };
    addChildComponent (matchBtn);   // (PW.4 C10: shown only where onSelectMatching is set)
}

juce::String CommandPicker::rowTextFor (int row) const
{
    // "U   FX PAD": the code and the name, the rest is on the card
    const auto& c = cmds()[(size_t) row];
    juce::String name = nameFor ? nameFor (c) : juce::String();
    if (name.isEmpty()) name = c.name;
    if (name.startsWith ("CHOP ")) name = name.substring (5);
    return juce::String (c.code).paddedRight (' ', 4) + name;
}

void CommandPicker::open (int currentCmd, uint8_t currentParam)
{
    const auto& cmds = this->cmds();
    list.repaint();   // (Test Build 6: the list may be another one than last time; its rows are read when drawn)
    if (clearBtn.isVisible() != (onClear != nullptr) || matchBtn.isVisible() != (onSelectMatching != nullptr)) resized();
    int row = 0;
    bool same = false;
    for (int i = 0; i < (int) cmds.size(); ++i)
    {
        const auto& c = cmds[(size_t) i];
        if (c.cmd != currentCmd) continue;
        if (! c.extended || (c.param >> 4) == (currentParam >> 4)) { row = i; same = ! (currentCmd == 0 && currentParam == 0); break; }
    }
    shownRow = -1;
    opening = true;
    select (row);
    opening = false;
    if (same) param = currentParam;   // the value already in the cell
    live = same && cmds[(size_t) row].cmd != kCmdChord;   // (PF-012: an existing command is edited in place; a chord has its own list)
    setVisible (true);
    toFront (true);
    list.ensureVisible (list.selected);
    grabKeyboardFocus();
    repaint();
}

void CommandPicker::select (int row)
{
    const auto& cmds = this->cmds();
    if (row < 0 || row >= (int) cmds.size()) return;
    list.selected = row;
    list.ensureVisible (row);
    if (row != shownRow)
    {
        shownRow = row;
        loadCard();
        if (! opening) liveOut();   // (another command picked while editing in place: that one, at its first example)
    }
    list.repaint();
    repaint();
}

void CommandPicker::liveOut()
{
    const auto& cmds = this->cmds();
    if (! live || ! onLive || list.selected < 0 || list.selected >= (int) cmds.size()) return;
    CommandInfo c = cmds[(size_t) list.selected];
    if (c.cmd == kCmdChord) return;
    c.param = param;
    onLive (c);
}

void CommandPicker::loadCard()
{
    const auto& c = cmds()[(size_t) list.selected];
    parts = partsFor ? partsFor (c) : commandParts (c, false);
    examples = examplesFor ? examplesFor (c) : commandExamples (c, false);
    param = examples.empty() ? c.param : examples.front();   // start from the first example
    digit = -1;
}

void CommandPicker::pick (int row)
{
    select (row);
    insert();
}

void CommandPicker::insert()
{
    const auto& cmds = this->cmds();
    if (list.selected < 0 || list.selected >= (int) cmds.size()) return;
    CommandInfo c = cmds[(size_t) list.selected];
    c.param = param;
    if (onPick) onPick (c);
}

void CommandPicker::pickExample (int k)
{
    if (k < 0 || k >= (int) examples.size()) return;
    param = examples[(size_t) k];
    if (live) { repaint(); liveOut(); return; }   // (editing in place: the example's value, the window still open)
    fromExample = true;
    insert();
    fromExample = false;
}

void CommandPicker::choose (int p, int k)
{
    if (p < 0 || p >= (int) parts.size() || k < 0 || k >= (int) parts[(size_t) p].choices.size()) return;
    const auto& part = parts[(size_t) p];
    const int v = part.choices[(size_t) k].first & part.mask;
    param = (uint8_t) ((param & ~(part.mask << part.shift)) | (v << part.shift));
    repaint();
    liveOut();
}

void CommandPicker::nudge (int p, int by)
{
    if (p < 0 || p >= (int) parts.size()) { param = (uint8_t) juce::jlimit (0, 255, (int) param + by); repaint(); liveOut(); return; }
    const auto& part = parts[(size_t) p];
    const int v = juce::jlimit (0, part.mask, ((param >> part.shift) & part.mask) + by);
    param = (uint8_t) ((param & ~(part.mask << part.shift)) | (v << part.shift));
    repaint();
    liveOut();
}

void CommandPicker::typeDigit (int h)
{
    if (digit < 0 || digit >= (int) parts.size()) return;
    const auto& part = parts[(size_t) digit];
    if (part.mask == 0xFF) param = (uint8_t) (((param << 4) | h) & 0xFF);   // XX: type both digits, like the pattern
    else
    {
        param = (uint8_t) ((param & ~(part.mask << part.shift)) | ((h & part.mask) << part.shift));
        if (digit + 1 < (int) parts.size()) ++digit;                         // X, then on to Y
    }
    repaint();
    liveOut();
}

juce::String CommandPicker::readout() const
{
    const auto& cmds = this->cmds();
    if (list.selected < 0 || list.selected >= (int) cmds.size()) return {};
    const auto& c = cmds[(size_t) list.selected];
    const juce::String code = juce::String::charToString ((juce::juce_wchar) commandChar (c.cmd));
    const juce::String hex = hex2 (param);
    juce::String d = describe ? describe (c.cmd, param) : juce::String (describeCommand (c.cmd, param));
    d = d.fromFirstOccurrenceOf (": ", false, false).upToFirstOccurrenceOf ("  (", false, false);
    return code + " " + hex.substring (0, 1) + " " + hex.substring (1) + " = " + d;
}

juce::StringArray CommandPicker::wrap (const juce::String& text, int chars)
{
    juce::StringArray out;
    juce::String line;
    for (auto& w : juce::StringArray::fromTokens (text, " ", ""))
    {
        if (w.isEmpty()) continue;
        if (line.isNotEmpty() && line.length() + 1 + w.length() > chars) { out.add (line); line.clear(); }
        line = line.isEmpty() ? w : line + " " + w;
    }
    if (line.isNotEmpty()) out.add (line);
    return out;
}

bool CommandPicker::pol() const { return PixelFont::polar && modern::live().polar(); }
juce::Rectangle<float> CommandPicker::window() const { return pol() ? modern::polar::dialog (getLocalBounds().toFloat(), modern::live()).box : getLocalBounds().toFloat(); }
void CommandPicker::paintPolar (juce::Graphics& g)
{
    namespace P = modern::polar; const auto& T = modern::live(); const auto d = P::dialog (getLocalBounds().toFloat(), T); const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
    P::paintDialog (g, d, T, "EFFECT COMMANDS", {}, place, juce::String::fromUTF8 ("\xe2\x86\x91 \xe2\x86\x93 SELECT COMMAND") + dot + "TYPE ITS LETTER TO JUMP" + dot + "ENTER TO INSERT");
    const auto lb = list.getBounds().toFloat();
    P::pane (g, juce::Rectangle<float> (lb.getX() - T.s (4), lb.getY() - T.s (36), lb.getWidth() + T.s (8), lb.getHeight() + T.s (40)), T);
    P::tableHead (g, { lb.getX() - T.s (3), lb.getY() - T.s (35), lb.getWidth() + T.s (6), T.s (33) }, T, { { "COMMAND / NAME", 0.0f } });
    digitBoxes.clear(); exampleRows.clear();
    const auto card = cardArea.expanded (T.s (18), T.s (14)); g.setColour (P::col::of (0x1d2630)); g.fillRoundedRectangle (card, T.s (3)); g.setColour (P::col::of (0x3f4f5c)); g.drawRoundedRectangle (card.reduced (0.5f), T.s (3), 1.0f);
    const auto& cmds = this->cmds(); if (list.selected < 0 || list.selected >= (int) cmds.size() || cardArea.isEmpty()) return;
    const auto& c = cmds[(size_t) list.selected]; auto r = cardArea; const auto yellow = P::col::hex;
    auto name = nameFor ? nameFor (c) : juce::String(); if (name.isEmpty()) name = c.name;
    const bool chop = name.startsWith ("CHOP "); if (chop) name = name.substring (5) + " (CHOPPAGE)";
    auto line = [&] (const juce::String& s, float h, float px, juce::Colour col) { const auto f = T.label (P::css (px)); const auto a = r.removeFromTop (T.s (h)); g.setFont (f); g.setColour (col); g.drawText (s, a, juce::Justification::centredLeft, true); };
    auto lines = [&] (const juce::String& s, float px, juce::Colour col)   // (wrapped to the card's width, never cut short)
    {
        juce::AttributedString a; a.setText (s); a.setFont (T.label (P::css (px))); a.setColour (col); a.setJustification (juce::Justification::topLeft); a.setLineSpacing (T.s (3));
        juce::TextLayout tl; tl.createLayout (a, r.getWidth()); const float h = std::min (tl.getHeight(), std::max (0.0f, r.getHeight())); tl.draw (g, r.withHeight (h)); r.removeFromTop (h + T.s (5));
    };
    {
        auto a = r.removeFromTop (T.s (30)); const auto code = juce::String (c.code); const auto m = T.mono (P::css (18));
        g.setFont (m); g.setColour (yellow); g.drawText (code, a, juce::Justification::centredLeft); a.removeFromLeft (juce::GlyphArrangement::getStringWidth (m, code) + T.s (12));
        g.setFont (T.label (P::css (17))); g.setColour (T.text); g.drawText (name, a, juce::Justification::centredLeft, true);
    }
    r.removeFromTop (T.s (5)); g.setColour (P::col::of (0x465664)); g.fillRect (r.withHeight (1.0f)); r.removeFromTop (T.s (13));
    auto over = overviewFor ? overviewFor (c) : juce::String(); if (over.isEmpty()) over = c.overview;
    lines (over, 13.5f, T.text); r.removeFromTop (T.s (9));
    // the digits, large, each with what it is under it; beside them what the command will do
    {
        struct D { juce::String text, caption; int part; }; std::vector<D> ds; const auto hex = hex2 (param);
        ds.push_back ({ juce::String (c.code), name.upToFirstOccurrenceOf (" (", false, false), -1 });
        for (int p = 0; p < (int) parts.size(); ++p) ds.push_back ({ parts[(size_t) p].mask == 0xFF ? hex : parts[(size_t) p].shift == 4 ? hex.substring (0, 1) : hex.substring (1), afterDash (parts[(size_t) p].label).upToFirstOccurrenceOf (" (", false, false), p });
        const float side = T.s (64), colW = std::min (T.s (163), r.getWidth() * 0.62f / (float) std::max (1, (int) ds.size())); auto row = r.removeFromTop (side + T.s (24)); float x = row.getX();
        const auto cap = T.label (P::css (11)); const auto big = T.mono (P::css (30));
        for (const auto& it : ds)
        {
            const float w = std::max (side, juce::GlyphArrangement::getStringWidth (big, it.text) + T.s (22)); const auto b = juce::Rectangle<float> (x + (colW - w) * 0.5f, row.getY(), w, side).toNearestInt().toFloat(); const bool typing = it.part >= 0 && it.part == digit;
            g.setColour (P::col::of (0x121922)); g.fillRoundedRectangle (b, T.s (4)); if (typing) { g.setColour (yellow.withAlpha (0.16f)); g.fillRoundedRectangle (b, T.s (4)); }
            g.setColour (it.part >= 0 ? yellow.withAlpha (typing ? 1.0f : 0.75f) : P::col::of (0x5b6c7a)); g.drawRoundedRectangle (b.reduced (0.5f), T.s (4), typing ? 2.0f : 1.0f);
            g.setFont (big); g.setColour (it.part >= 0 ? yellow : P::col::of (0xb5c5d1)); g.drawText (it.text, b, juce::Justification::centred);
            const float cw = juce::GlyphArrangement::getStringWidth (cap, it.caption), room = colW - T.s (6);
            modern::paint::text (g, it.caption, { x, b.getBottom() + T.s (4), colW, T.s (20) }, cw > room ? cap.withHorizontalScale (std::max (0.62f, room / cw)) : cap, P::col::of (0xc4d1db), juce::Justification::centred);
            digitBoxes.push_back (it.part >= 0 ? b : juce::Rectangle<float>()); x += colW;
        }
        const auto say = juce::Rectangle<float> (x + T.s (12), row.getY(), row.getRight() - x - T.s (12), T.s (68)); P::field (g, say, T);
        auto in = say.reduced (T.s (12), T.s (8)); const auto said = juce::String::charToString ((juce::juce_wchar) commandChar (c.cmd)) + hex + " = " + readout().fromFirstOccurrenceOf (" = ", false, false);
        g.setFont (T.label (P::css (14))); g.setColour (yellow); g.drawFittedText (said, in.removeFromTop (T.s (27)).toNearestInt(), juce::Justification::centredLeft, 1, 0.6f);
        g.setFont (T.label (P::css (11.5f))); g.setColour (T.text); g.drawFittedText (c.cmd == kCmdChord ? "ENTER: THE CHORD LIST" : "CLICK A DIGIT, TYPE 0-F OR TURN THE MOUSE WHEEL", in.toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        r.removeFromTop (T.s (8));
    }
    for (const auto& part : parts)
    {
        juce::StringArray named; for (const auto& ch : part.choices) { const juce::String n (ch.second); const bool plain = n.length() <= 2 || n.matchesWildcard ("? (*)", true); if (! plain || part.mask == 0xFF) named.add (n); }
        if (part.choices.empty()) continue;
        lines (afterDash (part.label) + ": " + (named.isEmpty() ? juce::String::fromUTF8 ("0\xe2\x80\x93" "F") : named.joinIntoString (dot)), 12, P::col::of (0xc4d1db));
    }
    r.removeFromTop (T.s (6));
    if (! examples.empty() && r.getHeight() > T.s (60))
    {
        line (juce::String::fromUTF8 ("EXAMPLES \xe2\x80\x94 CLICK ONE TO PUT IT IN"), 22, 12, P::col::of (0xa7b7c5));
        const float rh = T.s (34); const int n = std::min ((int) examples.size(), std::max (0, (int) ((r.getHeight() - T.s (8)) / rh))); auto box = r.removeFromTop (rh * (float) n + T.s (8)); P::field (g, box, T); float y = box.getY() + T.s (4);
        for (int k = 0; k < n; ++k, y += rh)
        {
            const auto row = juce::Rectangle<float> (box.getX() + T.s (4), y, box.getWidth() - T.s (8), rh); const uint8_t v = examples[(size_t) k];
            auto say = describe ? describe (c.cmd, v) : juce::String (describeCommand (c.cmd, v)); say = say.fromFirstOccurrenceOf (": ", false, false).upToFirstOccurrenceOf ("  (", false, false);
            if (v == param) { g.setColour (P::col::of (0x3b3a2c)); g.fillRoundedRectangle (row.reduced (0, 1), T.s (2)); g.setColour (P::col::of (0xbfa24f)); g.drawRoundedRectangle (row.reduced (0.5f, 1.5f), T.s (2), 1.0f); }
            g.setFont (T.mono (P::css (14))); g.setColour (v == param ? P::col::value : yellow); g.drawText (juce::String::charToString ((juce::juce_wchar) commandChar (c.cmd)) + hex2 (v), row.reduced (T.s (11), 0), juce::Justification::centredLeft);
            g.setFont (T.label (P::css (13.5f))); g.setColour (T.text); g.drawText (say, row.withTrimmedLeft (T.s (94)), juce::Justification::centredLeft, true); exampleRows.push_back (row);
        }
    }
}

void CommandPicker::paint (juce::Graphics& g)
{
    if (pol()) { paintPolar (g); return; }
    Theme::panelBox (g, getLocalBounds().toFloat(), "EFFECT COMMANDS");
    const float px = Theme::px;
    const auto& cmds = this->cmds();
    digitBoxes.clear();
    exampleRows.clear();
    if (list.selected < 0 || list.selected >= (int) cmds.size() || cardArea.isEmpty()) return;
    const auto& c = cmds[(size_t) list.selected];
    const float cell = px * PixelFont::kCellW;
    const float lineH = PixelFont::textHeight (px) + px * 2;
    const int chars = std::max (10, (int) (cardArea.getWidth() / cell));
    auto r = cardArea;
    const auto yellow = digitColour();
    juce::String name = nameFor ? nameFor (c) : juce::String();
    if (name.isEmpty()) name = c.name;
    const bool chop = name.startsWith ("CHOP ");
    if (chop) name = name.substring (5);
    const juce::String code (c.code);

    // the card's title, underlined: "U - FX PAD (CHOPPAGE)"
    PixelFont::draw (g, code + " - " + name + (chop ? " (CHOPPAGE)" : ""), r.getX(), r.getY(), px, Theme::ink);
    r.removeFromTop (lineH);
    g.setColour (Theme::ink.withAlpha (0.5f));
    g.fillRect (r.getX(), r.getY(), r.getWidth(), std::max (1.0f, px * 0.5f));
    r.removeFromTop (px * 4);

    // what it does
    {
        juce::String over = overviewFor ? overviewFor (c) : juce::String();
        if (over.isEmpty()) over = c.overview;
        for (auto& s : wrap (over, chars)) { PixelFont::draw (g, s, r.getX(), r.getY(), px, Theme::ink); r.removeFromTop (lineH); }
    }
    r.removeFromTop (px * 5);

    // the digits, big, each with what it means under it (click one and type, or turn the wheel over it)
    {
        const float big = px * 2.2f;
        const float boxH = PixelFont::textHeight (big) + px * 4;
        const juce::String hex = hex2 (param);
        struct D { juce::String text, caption; int part; };
        std::vector<D> ds;
        ds.push_back ({ c.extended ? juce::String (c.code) : code, name, -1 });
        for (int p = 0; p < (int) parts.size(); ++p)
        {
            const auto& part = parts[(size_t) p];
            const juce::String t = part.mask == 0xFF ? hex : (part.shift == 4 ? hex.substring (0, 1) : hex.substring (1));
            ds.push_back ({ t, afterDash (part.label).upToFirstOccurrenceOf (" (", false, false), p });
        }
        float x = r.getX();
        for (auto& d : ds)
        {
            const float w = std::max (PixelFont::textWidth (d.text, big) + px * 8, PixelFont::textWidth (d.caption, px) + px * 2);
            if (x + w > r.getRight() && x > r.getX()) break;
            const juce::Rectangle<float> box (x + (w - (PixelFont::textWidth (d.text, big) + px * 8)) * 0.5f, r.getY(),
                                              PixelFont::textWidth (d.text, big) + px * 8, boxH);
            const bool typing = d.part >= 0 && d.part == digit;
            if (typing) { g.setColour (yellow.withAlpha (0.25f)); g.fillRoundedRectangle (box, px); }
            g.setColour (d.part >= 0 ? yellow : yellow.withAlpha (0.7f));
            g.drawRoundedRectangle (box, px, std::max (1.0f, px * (typing ? 0.8f : 0.5f)));
            PixelFont::drawCentred (g, d.text, box, big, yellow);
            PixelFont::drawCentred (g, d.caption, { x, box.getBottom() + px * 2, w, lineH }, px, Theme::ink);
            digitBoxes.push_back (d.part >= 0 ? box : juce::Rectangle<float>());
            x += w + px * 6;
        }
        // beside them: what it'll do, in words, and how to change it
        const float sx = x + px * 2;
        const int sideChars = std::max (8, (int) ((r.getRight() - sx) / cell));
        auto said = wrap ("= " + readout().fromFirstOccurrenceOf (" = ", false, false), sideChars);
        auto hint = wrap (c.cmd == kCmdChord ? "ENTER: THE CHORD LIST" : "CLICK A DIGIT, TYPE 0-F OR TURN THE WHEEL", sideChars);
        float sy = r.getY();
        for (auto& s : said) { PixelFont::draw (g, s, sx, sy, px, yellow); sy += lineH; }
        for (auto& s : hint) { PixelFont::draw (g, s, sx, sy, px, Theme::ink); sy += lineH; }
        r.removeFromTop (std::max (boxH + px * 2 + lineH, sy - r.getY()) + px * 5);
    }

    // what each digit can be ("PADS: 1 STUTTER - 2 ROLL ...")
    for (auto& part : parts)
    {
        juce::StringArray named;
        for (auto& ch : part.choices)
        {
            const juce::String n (ch.second);
            const bool plain = n.length() <= 2 || n.matchesWildcard ("? (*)", true);
            if (! plain || part.mask == 0xFF) named.add (n);
        }
        if (part.choices.empty()) continue;   // (# CHORD: its values are the chord list)
        const juce::String line = afterDash (part.label) + ": " + (named.isEmpty() ? juce::String ("0-F") : named.joinIntoString ("  -  "));
        for (auto& s : wrap (line, chars)) { PixelFont::draw (g, s, r.getX(), r.getY(), px, Theme::ink); r.removeFromTop (lineH); }
    }
    r.removeFromTop (px * 4);

    // examples, in a box: click one to put it in
    if (! examples.empty())
    {
        PixelFont::draw (g, "EXAMPLES - CLICK ONE TO PUT IT IN", r.getX(), r.getY(), px, Theme::ink);
        r.removeFromTop (lineH + px);
        const float rowH = lineH + px * 2;
        const int n = std::min ((int) examples.size(), std::max (0, (int) ((r.getHeight() - px * 4) / rowH)));   // (as many as fit)
        auto box = r.removeFromTop (rowH * (float) n + px * 4);
        g.setColour (Theme::ink.withAlpha (0.5f));
        g.drawRoundedRectangle (box, px, std::max (1.0f, px * 0.5f));
        float y = box.getY() + px * 2;
        for (int k = 0; k < n; ++k)
        {
            const juce::Rectangle<float> row (box.getX() + px, y, box.getWidth() - px * 2, rowH);
            const uint8_t v = examples[(size_t) k];
            juce::String d = describe ? describe (c.cmd, v) : juce::String (describeCommand (c.cmd, v));
            d = d.fromFirstOccurrenceOf (": ", false, false).upToFirstOccurrenceOf ("  (", false, false);
            const juce::String t = juce::String::charToString ((juce::juce_wchar) commandChar (c.cmd)) + hex2 (v);
            if (v == param) { g.setColour (yellow.withAlpha (0.18f)); g.fillRect (row); }
            PixelFont::draw (g, t, row.getX() + px * 2, row.getY() + px * 1.5f, px, yellow);
            PixelFont::draw (g, d.substring (0, std::max (0, chars - 7)), row.getX() + px * 2 + cell * 5, row.getY() + px * 1.5f, px, Theme::ink);
            exampleRows.push_back (row);
            y += rowH;
        }
    }
}

void CommandPicker::resized()
{
    if (pol())
    {
        namespace P = modern::polar; const auto& T = modern::live(); const auto d = P::dialog (getLocalBounds().toFloat(), T); auto body = d.body.toNearestInt();
        list.polarRowH = 34;
        auto l = body.removeFromLeft (std::min (T.si (350), body.getWidth() * 2 / 5)); body.removeFromLeft (T.si (12)); list.setBounds (l.withTrimmedTop (T.si (36)).reduced (T.si (4), 0).withTrimmedBottom (T.si (4)));
        cardArea = body.toFloat().reduced (T.s (18), T.s (14));
        auto foot = d.foot.toNearestInt().reduced (T.si (13), 0).withSizeKeepingCentre (d.foot.toNearestInt().getWidth() - T.si (26), T.si (34));
        auto put = [&] (PixButton& b, bool show) { b.setVisible (show); if (! show) { b.setBounds ({}); return; } b.setBounds (foot.removeFromRight (P::keyW (T, b.getButtonText()) + T.si (10))); foot.removeFromRight (T.si (8)); };
        put (cancelBtn, true); insertBtn.setToggleState (true, juce::dontSendNotification); insertBtn.setClickingTogglesState (false); put (insertBtn, true); put (clearBtn, onClear != nullptr);
        put (matchBtn, onSelectMatching != nullptr && foot.getWidth() > T.si (420) + P::keyW (T, matchBtn.getButtonText()));
        repaint(); return;
    }
    insertBtn.setToggleState (false, juce::dontSendNotification);
    const float px = Theme::px;
    auto r = getLocalBounds().reduced ((int) (px * 2));
    r.removeFromTop ((int) (PixelFont::textHeight (px) + px * 2));
    const int rowH = (int) (px * 11);
    // the list down the left: a code and a name
    list.setBounds (r.removeFromLeft ((int) (px * PixelFont::kCellW * 24 + px * 4)));
    r.removeFromLeft ((int) (px * 6));
    auto bottom = r.removeFromBottom (rowH);
    cancelBtn.setBounds (bottom.removeFromRight ((int) (px * PixelFont::kCellW * 12 + px * 6)));
    bottom.removeFromRight ((int) (px * 2));
    insertBtn.setBounds (bottom.removeFromRight ((int) (px * PixelFont::kCellW * 14 + px * 6)));
    bottom.removeFromRight ((int) (px * 2));
    clearBtn.setVisible (onClear != nullptr);
    clearBtn.setBounds (onClear != nullptr ? bottom.removeFromRight ((int) (px * PixelFont::kCellW * 11 + px * 6)) : juce::Rectangle<int>());
    // (PW.4 C10) SELECT ALL MATCHING: at the bottom's left, where there's room for it
    const int mw = (int) (px * PixelFont::kCellW * 19 + px * 6);
    const bool matchFits = onSelectMatching != nullptr && bottom.getWidth() >= mw + (int) (px * 4);
    matchBtn.setVisible (matchFits);
    matchBtn.setBounds (matchFits ? bottom.removeFromLeft (mw) : juce::Rectangle<int>());
    r.removeFromBottom ((int) (px * 2));
    cardArea = r.toFloat();
    repaint();
}

void CommandPicker::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    if (pol() && ! window().contains (p)) { if (onClose) onClose(); else if (onCancel) onCancel(); return; }   // (beside the window)
    for (int k = 0; k < (int) exampleRows.size(); ++k)
        if (exampleRows[(size_t) k].contains (p)) { pickExample (k); return; }
    for (int k = 0; k < (int) digitBoxes.size(); ++k)
        if (! digitBoxes[(size_t) k].isEmpty() && digitBoxes[(size_t) k].contains (p))
        {
            digit = k - 1;   // (box 0 is the command's letter)
            grabKeyboardFocus();
            repaint();
            return;
        }
    digit = -1;
    grabKeyboardFocus();
    repaint();
}

void CommandPicker::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    for (int k = 0; k < (int) digitBoxes.size(); ++k)
        if (! digitBoxes[(size_t) k].isEmpty() && digitBoxes[(size_t) k].contains (e.position))
        {
            const float d = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : -w.deltaX;
            if (d != 0.0f) nudge (k - 1, d > 0 ? 1 : -1);
            return;
        }
}

bool CommandPicker::keyPressed (const juce::KeyPress& k)
{
    const auto& cmds = this->cmds();
    const int n = (int) cmds.size();
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::escapeKey) { if (digit >= 0) { digit = -1; repaint(); return true; } if (onCancel) onCancel(); return true; }
    if (code == juce::KeyPress::returnKey) { insert(); return true; }
    if (onClear && digit < 0 && (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)) { onClear(); return true; }
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
    {
        select (juce::jlimit (0, n - 1, list.selected + (code == juce::KeyPress::upKey ? -1 : 1)));
        return true;
    }
    if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
    {
        nudge (digit, code == juce::KeyPress::leftKey ? -1 : 1);   // (no digit picked: the whole value)
        return true;
    }
    if (code == juce::KeyPress::tabKey)
    {
        // Tab: from digit to digit
        digit = parts.empty() ? -1 : (digit + 1 >= (int) parts.size() ? 0 : digit + 1);
        repaint();
        return true;
    }
    const auto ch = juce::CharacterFunctions::toUpperCase (k.getTextCharacter());
    // a digit picked: 0-F type into it
    if (digit >= 0)
    {
        const int h = (ch >= '0' && ch <= '9') ? ch - '0' : (ch >= 'A' && ch <= 'F') ? 10 + ch - 'A' : -1;
        if (h >= 0) { typeDigit (h); return true; }
    }
    // otherwise typing a command's letter or digit jumps to it (E again steps through the E commands)
    if ((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || ch == '#' || ch == '@' || ch == '$' || ch == '!' || ch == '?')
    {
        for (int step = 1; step <= n; ++step)
        {
            const int i = (list.selected + step) % n;
            if (cmds[(size_t) i].code[0] == (char) ch) { select (i); break; }
        }
        return true;
    }
    return true;   // (the menu keeps the keyboard while it's open)
}
} // namespace prv::ui
