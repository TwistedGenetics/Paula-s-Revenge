// Twisted Tracker - (PW.15, the owner's LOAD screen) LOAD: the ten projects last opened or saved, the latest first; NEW PROJECT, BROWSE FILES, CANCEL. A double click (or RETURN) opens one;
// one that isn't where it was says so and isn't tried. Drawn as the app's other dialogues (Sheet, Board). Playing goes on under it.
#pragma once

#include "Board.h"

namespace prv::ui
{
class LoadPanel : public juce::Component
{
public:
    LoadPanel() : board (*this) { setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true); setVisible (false); }
    std::function<void (const juce::File&)> onOpen;
    std::function<void()> onNew, onBrowse;
    struct Row { juce::File file; bool there = false; juce::String when; };

    void show (juce::Component& parent, const juce::StringArray& recent)
    {
        rows.clear(); picked = -1; said = {};
        const auto now = juce::Time::getCurrentTime();
        for (const auto& p : recent)
        {
            Row r; r.file = juce::File (p); r.there = r.file.existsAsFile();
            if (r.there) { const auto t = r.file.getLastModificationTime(); const bool today = t.getYear() == now.getYear() && t.getDayOfYear() == now.getDayOfYear(); r.when = today ? "TODAY " + t.formatted ("%H:%M") : t.formatted ("%d %b %Y").toUpperCase(); }
            if (picked < 0 && r.there) picked = (int) rows.size();
            rows.push_back (r);
        }
        if (getParentComponent() != &parent) parent.addChildComponent (this);
        setBounds (parent.getLocalBounds()); setVisible (true); toFront (false); build(); grabKeyboardFocus();
    }
    void close() { board.clear(); rows.clear(); setVisible (false); }
    const std::vector<Row>& shownRows() const { return rows; }
    juce::Rectangle<float> rowArea (int k) const { return k >= 0 && k < (int) areas.size() ? areas[(size_t) k] : juce::Rectangle<float>(); }
    int  selected() const { return picked; }
    void select (int k) { if (k < 0 || k >= (int) rows.size()) return; picked = k; said = {}; build(); }
    void open (int k)
    {
        if (k < 0 || k >= (int) rows.size()) return;
        const auto f = rows[(size_t) k].file;
        if (! f.existsAsFile()) { rows[(size_t) k].there = false; picked = k; said = "IT ISN'T THERE ANY MORE: MOVED, RENAMED, DELETED, OR ON A DRIVE THAT ISN'T CONNECTED. BROWSE FILES FINDS IT WHERE IT IS NOW."; build(); return; }
        close(); if (onOpen) onOpen (f);
    }
    void pretend() { for (size_t i = 0; i < rows.size(); ++i) { rows[i].there = i != 3; rows[i].when = i == 0 ? "TODAY 21:14" : juce::String (30 - (int) i * 2) + " DEC 2026"; } picked = 0; build(); }   // (the manual's picture)
    const Board& shown() const { return board; }
    juce::Rectangle<int> panel() const { return box.toNearestInt(); }
    const juce::String& message() const { return said; }

    void paint (juce::Graphics& g) override
    {
        const auto& T = modern::live(); auto S = [this] (float v) { return board.S (v); };
        g.fillAll (pc (0xb8080b0f));
        board.paint (g);
        g.setColour (boardcol::cyan); g.setFont (T.label (24)); g.drawText ("LOAD", titleArea, juce::Justification::centredLeft, true);
        auto words = [&] (const juce::String& t, juce::Rectangle<float> r, float h, juce::Colour c, juce::Justification j)
        {
            const float w = Board::widthOf (t, S (h)); g.setColour (c); g.setFont (T.label (w > r.getWidth() && w > 0 ? std::max (h * 0.75f, h * r.getWidth() / w) : h)); g.drawText (t, r, j, true);
        };
        for (size_t i = 0; i < rows.size(); ++i)
        {
            const auto& w = rows[i]; auto a = areas[i]; const bool on = (int) i == picked;
            g.setColour (on ? pc (0xff1d3c4c) : i % 2 == 0 ? pc (0xff161c24) : pc (0xff1a2029)); g.fillRoundedRectangle (a, S (3));
            if (on) { g.setColour (boardcol::cyan); g.drawRoundedRectangle (a.reduced (0.5f), S (3), 1.2f); }
            a = a.reduced (S (12), 0);
            words (w.there ? w.when : juce::String ("NOT FOUND"), a.removeFromRight (S (126)), 17, w.there ? boardcol::soft : boardcol::amber, juce::Justification::centredRight); a.removeFromRight (S (12));
            words (w.file.getFileNameWithoutExtension(), a.removeFromLeft (a.getWidth() * 0.5f), 21, w.there ? boardcol::text : pc (0xff8997a6), juce::Justification::centredLeft); a.removeFromLeft (S (12));
            words (w.file.getParentDirectory().getFullPathName(), a, 16, w.there ? boardcol::soft : pc (0xff8997a6), juce::Justification::centredLeft);
        }
    }
    void resized() override { if (isVisible()) build(); }
    void mouseDown (const juce::MouseEvent& e) override { grabKeyboardFocus(); select (at (e)); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { open (at (e)); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) close();
        else if (k == juce::KeyPress::returnKey) open (picked);
        else if (k == juce::KeyPress::upKey) select (std::max (0, picked - 1));
        else if (k == juce::KeyPress::downKey) select (std::min ((int) rows.size() - 1, picked + 1));
        else return false;   // (Space, the transport keys: playing goes on being yours)
        return true;
    }

private:
    Board board; std::vector<Row> rows; std::vector<juce::Rectangle<float>> areas; juce::Rectangle<float> box, titleArea; juce::String said; int picked = -1;
    int at (const juce::MouseEvent& e) const { for (size_t i = 0; i < areas.size(); ++i) if (areas[i].contains (e.position)) return (int) i; return -1; }
    void build()
    {
        board.clear(); areas.clear(); auto S = [this] (float v) { return board.S (v); };
        const float w = std::min (S (900), (float) getWidth() - S (24)), rowH = S (38), n = (float) std::max (1, (int) rows.size());
        box = juce::Rectangle<float> (w, std::min (S (58) + S (30) + n * (rowH + S (4)) + S (44) + S (68), (float) getHeight() - S (10))).withCentre (getLocalBounds().toFloat().getCentre());
        board.plate (box); auto r = box.reduced (S (20), 0); titleArea = r.removeFromTop (S (52)); r.removeFromTop (S (6));
        board.text (rows.empty() ? "NOTHING OPENED OR SAVED YET: BROWSE FILES FINDS A SONG OR A MODULE" : "YOUR LATEST PROJECTS. DOUBLE-CLICK ONE TO OPEN IT", r.removeFromTop (S (28)), 18, boardcol::soft); r.removeFromTop (S (2));
        auto keys = r.removeFromBottom (S (60)).withSizeKeepingCentre (r.getWidth(), S (42)); const auto note = r.removeFromBottom (S (44)); if (said.isNotEmpty()) board.text (said, note, 17, boardcol::amber, 2);
        const float each = std::min (rowH + S (4), r.getHeight() / n); for (size_t i = 0; i < rows.size(); ++i) areas.push_back (r.removeFromTop (each).withTrimmedBottom (S (4)));
        auto key = [&] (const char* t, bool right, std::function<void()> fn, Board::Look look = Board::Look::Normal, bool enabled = true) { const float kw = board.keyWidth (t, S (42)); board.key (t, right ? keys.removeFromRight (kw) : keys.removeFromLeft (kw), std::move (fn), look, enabled); if (right) keys.removeFromRight (S (9)); else keys.removeFromLeft (S (9)); };
        const bool can = picked >= 0 && picked < (int) rows.size() && rows[(size_t) picked].there;
        key ("OPEN", false, [this] { open (picked); }, Board::Look::Main, can);
        key ("NEW PROJECT", false, [this] { close(); if (onNew) onNew(); });
        key ("BROWSE FILES...", false, [this] { close(); if (onBrowse) onBrowse(); });
        key ("CANCEL", true, [this] { close(); });
        repaint();
    }
};
} // namespace prv::ui
