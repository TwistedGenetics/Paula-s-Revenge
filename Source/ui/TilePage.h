#pragma once
// Paula's Revenge - (PW.7, POLAR) the approved page of large keys to choose a sound or an effect from: a search, the keys, what the picked one is,
// and LOAD. A press picks; a second press, a double-click, RETURN or LOAD takes it. The arrows move; typing searches; ESC goes back
#include "modern/PolarPage.h"

namespace prv::ui
{
class TilePage : public juce::Component
{
public:
    struct Tile { juce::String name, detail; int id = 0; };
    std::function<void (int id)> onChoose;
    std::function<void()> onCancel;
    juce::String heading, loadText { "LOAD" };
    PixButton loadBtn { "LOAD" }, cancelBtn { "CANCEL" };
    bool showCancel = true;

    TilePage()
    {
        setWantsKeyboardFocus (true); setOpaque (true);
        loadBtn.onClick = [this] { take(); };
        cancelBtn.onClick = [this] { if (onCancel) onCancel(); };
        addAndMakeVisible (loadBtn); addChildComponent (cancelBtn); addAndMakeVisible (search);
        search.onTextChange = [this] { filter(); };
        search.onReturnKey = [this] { grabKeyboardFocus(); if (shown.size() == 1) { picked = shown[0]; } refresh(); };
        search.onEscapeKey = [this] { if (search.isEmpty()) { if (onCancel) onCancel(); } else { search.clear(); grabKeyboardFocus(); } };
    }
    void open (std::vector<Tile> t, int currentId, const juce::String& head, const juce::String& load, const juce::String& find)
    {
        tiles = std::move (t); heading = head; loadBtn.setButtonText (load); findText = find; picked = -1; keys.clear();
        for (int i = 0; i < (int) tiles.size(); ++i)
        {
            if (tiles[(size_t) i].id == currentId) picked = i;
            auto b = std::make_unique<PixButton> (tiles[(size_t) i].name, true); b->setClickingTogglesState (false); b->setTooltip (tiles[(size_t) i].detail);
            b->getProperties().set ("prvKind", (int) modern::KeyKind::Normal);
            b->onClick = [this, i] { if (picked == i) take(); else { picked = i; grabKeyboardFocus(); refresh(); } };
            addAndMakeVisible (*b); keys.push_back (std::move (b));
        }
        search.setText ({}, false); filter();
    }
    int  pickedId() const { return picked >= 0 && picked < (int) tiles.size() ? tiles[(size_t) picked].id : -1; }
    void pickId (int id) { for (int i = 0; i < (int) tiles.size(); ++i) if (tiles[(size_t) i].id == id) picked = i; refresh(); }
    void take() { if (picked >= 0 && onChoose) { auto f = onChoose; f (pickedId()); } }
    int  numTiles() const { return (int) tiles.size(); }
    int  numShown() const { return (int) shown.size(); }
    PixButton& tileKey (int i) { return *keys[(size_t) i]; }
    juce::TextEditor& searchField() { return search; }

    void resized() override
    {
        namespace P = modern::polar; const auto& T = modern::live(); const int gap = T.si (7), pad = T.si (9);
        P::Page page (T, getLocalBounds(), false); auto r = page.r;
        P::searchBox (search, T, findText); search.setBounds (r.removeFromTop (T.si (35))); r.removeFromTop (gap);
        auto foot = r.removeFromBottom (T.si (30)); r.removeFromBottom (gap);
        loadBtn.setBounds (foot.removeFromLeft (P::keyW (T, loadBtn.getButtonText()))); foot.removeFromLeft (T.si (5));
        cancelBtn.setVisible (showCancel); if (showCancel) cancelBtn.setBounds (foot.removeFromLeft (P::keyW (T, "CANCEL")));
        box = r.toFloat(); auto in = r.reduced (pad, 0).withTrimmedBottom (pad); in.removeFromTop (T.si (34));
        info = in.removeFromBottom (T.si (28)).toFloat(); in.removeFromBottom (gap);
        const int n = (int) shown.size(); cols = std::max (3, std::min (7, in.getWidth() / T.si (150)));
        const int rows = std::max (1, (n + cols - 1) / cols), g6 = T.si (6), h = juce::jlimit (T.si (24), T.si (48), (in.getHeight() - g6 * (rows - 1)) / rows);
        for (auto& k : keys) k->setVisible (false);
        for (int i = 0; i < n; ++i)
        {
            const int c = i % cols, x0 = in.getX() + (in.getWidth() + g6) * c / cols, x1 = in.getX() + (in.getWidth() + g6) * (c + 1) / cols - g6;
            auto& k = *keys[(size_t) shown[(size_t) i]]; k.setBounds (x0, in.getY() + (h + g6) * (i / cols), x1 - x0, h); k.setVisible (true);
        }
    }
    void paint (juce::Graphics& g) override
    {
        namespace P = modern::polar; const auto& T = modern::live(); const auto dot = juce::String::fromUTF8 (" \xc2\xb7 ");
        g.fillAll (T.window); P::module (g, box, T); P::moduleHeading (g, box.withHeight (T.s (34)).reduced (T.s (9), 0).translated (0, T.s (2)), T, heading);
        P::infoLine (g, info, T, shown.empty() ? juce::String ("NOTHING MATCHES") : picked < 0 ? juce::String ("PICK ONE") : "SELECTED" + dot + tiles[(size_t) picked].name + (tiles[(size_t) picked].detail.isEmpty() ? juce::String() : dot + tiles[(size_t) picked].detail));
    }
    bool keyPressed (const juce::KeyPress& k) override
    {
        const int code = k.getKeyCode();
        if (code == juce::KeyPress::escapeKey) { if (onCancel) onCancel(); return true; }
        if (code == juce::KeyPress::returnKey) { take(); return true; }
        const int d = code == juce::KeyPress::leftKey ? -1 : code == juce::KeyPress::rightKey ? 1 : code == juce::KeyPress::upKey ? -cols : code == juce::KeyPress::downKey ? cols : 0;
        if (d != 0 && ! shown.empty())
        {
            const int at = (int) (std::find (shown.begin(), shown.end(), picked) - shown.begin());
            picked = shown[(size_t) (at >= (int) shown.size() ? 0 : juce::jlimit (0, (int) shown.size() - 1, at + d))]; refresh(); return true;
        }
        const auto c = k.getTextCharacter(); const auto m = k.getModifiers();
        if (! m.isCommandDown() && ! m.isCtrlDown() && ! m.isAltDown() && juce::CharacterFunctions::isLetterOrDigit (c)) { search.grabKeyboardFocus(); search.setText (search.getText() + juce::String::charToString (c)); search.moveCaretToEnd(); return true; }
        return false;
    }
    void mouseDown (const juce::MouseEvent&) override { grabKeyboardFocus(); }

private:
    std::vector<Tile> tiles; std::vector<std::unique_ptr<PixButton>> keys; std::vector<int> shown;
    juce::TextEditor search; juce::String findText; int picked = -1, cols = 7; juce::Rectangle<float> box, info;
    void filter()
    {
        shown.clear(); const auto words = juce::StringArray::fromTokens (search.getText(), " ", "");
        for (int i = 0; i < (int) tiles.size(); ++i) { bool ok = true; for (const auto& w : words) if (w.isNotEmpty() && ! (tiles[(size_t) i].name + " " + tiles[(size_t) i].detail).containsIgnoreCase (w)) ok = false; if (ok) shown.push_back (i); }
        if (std::find (shown.begin(), shown.end(), picked) == shown.end()) picked = -1;
        resized(); refresh();
    }
    void refresh() { for (int i = 0; i < (int) keys.size(); ++i) keys[(size_t) i]->setToggleState (i == picked, juce::dontSendNotification); loadBtn.setEnabled (picked >= 0); repaint(); }
};
} // namespace prv::ui
