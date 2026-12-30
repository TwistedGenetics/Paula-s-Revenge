// Twisted Tracker - (PW-WP3) a dialogue over the whole window: a title, lines of words, maybe a name to type, steps with a progress bar, and
// its keys. RETURN is its main key, ESC its way out. Playing goes on under it.
#pragma once

#include "Board.h"

namespace prv::ui
{
class Sheet : public juce::Component
{
public:
    struct Line { juce::String text; float h = 19; juce::Colour colour = boardcol::text; bool step = false; int state = 0; juce::String small; };   // a step's state: 0 to come, 1 now, 2 done, 3 !
    struct Key { juce::String text; std::function<void()> fn; bool main = false, right = false; };
    struct Field { juce::String label, value; juce::String keyText; std::function<void()> fn; bool edit = false; };
    struct Content { juce::String title; std::vector<Line> lines; std::vector<Field> fields; std::vector<Key> keys; double progress = -1; int fieldsAfter = 1; std::function<void()> onEscape; };

    Sheet() : board (*this)
    {
        setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true);
        name.setMultiLine (false); name.setSelectAllWhenFocused (true);
        name.onReturnKey = [this] { mainKey(); };
        name.onEscapeKey = [this] { escape(); };
        addChildComponent (name);
    }
    void show (juce::Component& parent, Content c)
    {
        const bool was = isVisible() && content.title == c.title;
        content = std::move (c);
        if (getParentComponent() != &parent) parent.addChildComponent (this);
        for (const auto& f : content.fields) if (f.edit && ! was) name.setText (f.value, false);
        setBounds (parent.getLocalBounds());
        setVisible (true); toFront (false);
        build();
        if (! was) { if (name.isVisible()) name.grabKeyboardFocus(); else grabKeyboardFocus(); }
    }
    void close() { content = {}; board.clear(); name.setVisible (false); setVisible (false); }
    bool isShowing (const juce::String& title) const { return isVisible() && content.title == title; }
    const juce::String& title() const { return content.title; }
    const Content& now() const { return content; }
    juce::String typed() const { return name.getText(); }
    void setTyped (const juce::String& t) { name.setText (t, false); }
    const Board& shown() const { return board; }
    juce::Rectangle<int> panel() const { return box.toNearestInt(); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (pc (0xb8080b0f));
        board.paint (g);
        const auto& T = modern::live();
        g.setColour (boardcol::cyan); g.setFont (T.label (24));
        g.drawText (content.title, titleArea, juce::Justification::centredLeft, true);
    }
    void resized() override { if (isVisible()) build(); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) escape();
        else if (k == juce::KeyPress::returnKey) mainKey();
        else return false;   // (Space, the transport keys: playing goes on being yours)
        return true;
    }
    void mainKey() { for (const auto& k : content.keys) if (k.main) { auto f = k.fn; if (f) f(); return; } }
    void escape() { auto f = content.onEscape; if (f) f(); else close(); }

private:
    Content content;
    Board board;
    juce::TextEditor name;
    juce::Rectangle<float> box, titleArea;

    static float textHeight (const juce::String& t, float h, float w) { const auto& T = modern::live(); juce::AttributedString a; a.append (t, T.label (h)); a.setWordWrap (juce::AttributedString::byWord); juce::TextLayout l; l.createLayout (a, w); return l.getHeight(); }
    void build()
    {
        board.clear(); name.setVisible (false);
        auto S = [this] (float v) { return board.S (v); };
        const float w = std::min (S (780), (float) getWidth() - S (24)), in = w - S (40);
        float h = S (58);
        std::vector<float> hs;
        for (const auto& l : content.lines) { const float t = l.step ? S (32) : textHeight (l.text, l.h, in) + S (3); hs.push_back (t); h += t + S (9); }
        h += (float) content.fields.size() * S (50) + (content.progress >= 0 ? S (32) : 0) + S (70);
        box = juce::Rectangle<float> (w, std::min (h, (float) getHeight() - S (10))).withCentre (getLocalBounds().toFloat().getCentre());
        board.plate (box);
        auto r = box.reduced (S (20), 0);
        titleArea = r.removeFromTop (S (52));
        r.removeFromTop (S (6));
        auto fields = [&]
        {
            for (const auto& f : content.fields)
            {
                auto row = r.removeFromTop (S (42)); r.removeFromTop (S (8));
                board.text (f.label, row.removeFromLeft (S (96)), 18, boardcol::soft);
                if (f.keyText.isNotEmpty()) { const float kw = board.keyWidth (f.keyText, S (36)); board.key (f.keyText, row.removeFromRight (kw).withSizeKeepingCentre (kw, S (36)), f.fn); row.removeFromRight (S (10)); }
                if (f.edit)
                {
                    name.setVisible (true); name.setBounds (row.toNearestInt());
                    name.setColour (juce::TextEditor::backgroundColourId, pc (0xff10151c)); name.setColour (juce::TextEditor::textColourId, boardcol::text); name.setColour (juce::TextEditor::outlineColourId, pc (0xff475764)); name.setColour (juce::TextEditor::focusedOutlineColourId, boardcol::cyan);
                    name.applyFontToAllText (modern::live().label (20)); name.setIndents ((int) S (10), (int) S (9));
                }
                else board.text (f.value, row, 19);
            }
        };
        size_t i = 0;
        for (const auto& l : content.lines)
        {
            if ((int) i == content.fieldsAfter) fields();
            auto row = r.removeFromTop (hs[i]); r.removeFromTop (S (9));
            if (l.step)
            {
                static const char* mark[] = { "\xc2\xb7", "\xe2\x96\xb8", "\xe2\x9c\x93", "!" };
                auto m = row.removeFromLeft (S (34));
                board.text (l.state == 2 ? juce::String ("OK") : l.state == 1 ? juce::String (">") : l.state == 3 ? juce::String ("!") : juce::String ("-"), m, 18, l.state == 2 ? boardcol::green : l.state == 1 ? boardcol::cyan : l.state == 3 ? boardcol::amber : pc (0xff8997a6));
                juce::ignoreUnused (mark);
                const float tw = Board::widthOf (l.text, S (19)) * 1.04f + S (12);
                board.text (l.text, row.removeFromLeft (std::min (tw, row.getWidth())), 19, l.state == 0 ? pc (0xff8997a6) : l.colour);
                board.text (l.small, row, 17, boardcol::soft);
            }
            else board.text (l.text, row, l.h, l.colour, 8, juce::Justification::topLeft);
            ++i;
            if (i == 1 && content.progress >= 0) { board.bar (r.removeFromTop (S (22)), content.progress); r.removeFromTop (S (10)); }
        }
        if ((int) i <= content.fieldsAfter) fields();
        auto keys = box.reduced (S (18), 0).removeFromBottom (S (60)).withSizeKeepingCentre (w - S (36), S (42));
        float need = 0; for (const auto& k : content.keys) need += board.keyWidth (k.text, S (42)) + S (9);
        const float squeeze = std::min (1.0f, keys.getWidth() / std::max (1.0f, need));
        for (const auto& k : content.keys) if (k.right) { board.key (k.text, keys.removeFromRight (board.keyWidth (k.text, S (42)) * squeeze), k.fn, k.main ? Board::Look::Main : Board::Look::Normal); keys.removeFromRight (S (9) * squeeze); }
        for (const auto& k : content.keys) if (! k.right) { board.key (k.text, keys.removeFromLeft (board.keyWidth (k.text, S (42)) * squeeze), k.fn, k.main ? Board::Look::Main : Board::Look::Normal); keys.removeFromLeft (S (9) * squeeze); }
        repaint();
    }
};
} // namespace prv::ui
