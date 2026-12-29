// Paula's Revenge - a big-text question with a few answers, over the whole window
#pragma once

#include "modern/PolarPaint.h"
#include <JuceHeader.h>
#include "Widgets.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
class ChoiceBox : public juce::Component
{
public:
    // (Beta 2, workstream C) marked modern: under MUTATOR / POLAR (and their HERITAGE skins) its keys are the design system's
    // and it is drawn as a plate over a dimmed window; the retro skins as before
    ChoiceBox() { view.setViewedComponent (&holder, false); view.setScrollBarsShown (true, false); addChildComponent (view); setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true); }

    // shows it over `parent` (the whole of it); `done` gets the answer's index, or -1 (CANCEL / Esc)
    void show (juce::Component& parent, const juce::String& question, const juce::StringArray& answers, std::function<void (int)> done)
    {
        title = question;
        onDone = std::move (done);
        cursor = -1; find.clear(); scrolls = false; view.setVisible (false);
        buttons.clear();
        for (int i = 0; i <= answers.size(); ++i)
        {
            auto b = std::make_unique<PixButton> (i < answers.size() ? answers[i] : juce::String ("CANCEL"));
            const int answer = i < answers.size() ? i : -1;
            b->onClick = [this, answer] { finish (answer); };
            addAndMakeVisible (*b);
            buttons.push_back (std::move (b));
        }
        if (getParentComponent() != &parent) parent.addChildComponent (this);
        setBounds (parent.getLocalBounds());
        setVisible (true);
        toFront (true);
        grabKeyboardFocus();
        resized();
        repaint();
    }
    bool isShowing() const { return isVisible(); }
    void choose (int answer) { finish (answer); }   // (tests)
    const juce::String& getTitle() const { return title; }
    int  numAnswers() const { return (int) buttons.size() - 1; }
    juce::String answerText (int i) const { return i >= 0 && i < numAnswers() ? buttons[(size_t) i]->getButtonText() : juce::String(); }   // (tests)

    void paint (juce::Graphics& g) override
    {
        if (modern::appliesTo (*this))
        {
            const auto& T = modern::live();
            if (T.polar())
            {
                // (PW.7) the approved small window: its heading at the left, a rule, the answers
                namespace P = modern::polar;
                g.fillAll (juce::Colours::black.withAlpha (0.30f));
                g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (box.expanded (T.s (5)).translated (0, T.s (4)), T.s (8));
                P::panel (g, box, T);
                const auto f = T.label (P::css (15.5f)); g.setFont (f); g.setColour (P::col::heading);
                const float w = juce::GlyphArrangement::getStringWidth (f, title.toUpperCase());
                if (w > titleArea.getWidth()) g.drawFittedText (title.toUpperCase(), titleArea.toNearestInt(), juce::Justification::centredLeft, 3, 0.8f);
                else g.drawText (title.toUpperCase(), titleArea, juce::Justification::centredLeft, false);
                g.setColour (P::col::of (0x425464)); g.fillRect (titleArea.getX(), titleArea.getBottom(), titleArea.getWidth(), 1.0f);
                if (scrolls) { g.setFont (T.label (P::css (13.5f))); g.setColour (P::col::of (find.isEmpty() ? 0xa7b6c5 : 0xe8edf1)); g.drawText (find.isEmpty() ? juce::String (numAnswers()) + " IN THIS LIST: TYPE TO FIND ONE, OR SCROLL" : "FIND: " + find.toUpperCase() + "_   (" + juce::String (shownAnswers()) + " OF " + juce::String (numAnswers()) + ")", findArea, juce::Justification::centredLeft, true); }
                return;
            }
            g.fillAll (juce::Colours::black.withAlpha (0.55f));
            modern::paint::plate (g, box, T);
            modern::paint::text (g, title, titleArea, T.label (titleArea.getHeight() * 0.62f), T.accent, juce::Justification::centred, T.letterSpacing);
            return;
        }
        g.fillAll (juce::Colours::black.withAlpha (0.35f));
        g.setColour (Theme::panel);
        g.fillRect (box);
        Theme::bevel (g, box, true, std::max (1.0f, Theme::px * 0.5f));
        PixelFont::drawCentred (g, title, titleArea, Theme::px, Theme::ink);
    }
    void resized() override
    {
        const float px = Theme::px;
        const bool md = modern::appliesTo (*this);
        const auto& T = modern::live();
        if (md && T.polar())
        {
            namespace P = modern::polar; const int gap = T.si (4), pad = T.si (12), kh = T.si (31); const float size = 13.5f;
            int widest = T.si (300);
            for (auto& b : buttons) { b->getProperties().set ("prvTextH", T.s (P::css (size))); b->getProperties().set ("prvLeft", true); widest = std::max (widest, juce::roundToInt (P::wordsW (T, b->getButtonText().toUpperCase(), size)) + T.si (34)); }
            const int n = (int) buttons.size(), most = getWidth() - T.si (40), tw = juce::roundToInt (P::wordsW (T, title.toUpperCase(), 15.5f)) + T.si (6);
            const int w0 = std::max (widest, std::min (tw, std::max (widest, T.si (560))));
            const int lines = juce::jlimit (1, 3, (tw + w0 - 1) / std::max (1, w0)), headH = T.si (34) + (lines - 1) * T.si (21);
            const auto heightFor = [&] (int rows) { return headH + gap * 2 + rows * (kh + gap) + pad * 2 - gap; };
            const int cols = heightFor (n) > getHeight() - T.si (24) && n > 4 ? 2 : 1, rows = (n + cols - 1) / cols;
            // (PW.12) too many for the window even so (a big plug-in collection): one column that scrolls, CANCEL always in sight below it
            const bool was = std::exchange (scrolls, heightFor (rows) > getHeight() - T.si (24)); view.setVisible (scrolls);
            for (int i = 0; i + 1 < n && was != scrolls; ++i) { if (scrolls) holder.addAndMakeVisible (*buttons[(size_t) i]); else addAndMakeVisible (*buttons[(size_t) i]); }
            if (scrolls)
            {
                view.setScrollBarThickness (T.si (14)); view.setSingleStepSizes (10, kh + gap);
                const int wide = std::min (most, w0 + pad * 2 + view.getScrollBarThickness() + T.si (6)); box = getLocalBounds().withSizeKeepingCentre (wide, getHeight() - T.si (24)).toFloat();
                auto in = box.toNearestInt().reduced (pad); titleArea = in.removeFromTop (headH).toFloat(); in.removeFromTop (gap); findArea = in.removeFromTop (T.si (24)); in.removeFromTop (gap);
                buttons.back()->setBounds (in.removeFromBottom (kh)); in.removeFromBottom (gap * 2); view.setBounds (in); rowStep = kh + gap;
                const int cw = in.getWidth() - view.getScrollBarThickness() - T.si (6); int y = 0;
                for (int i = 0; i + 1 < n; ++i) { auto& b = *buttons[(size_t) i]; const bool on = matches (i); b.setVisible (on); if (on) { b.setBounds (0, y, cw, kh); y += rowStep; } }
                holder.setSize (cw, std::max (1, y)); return;
            }
            const int w = std::min (most, w0 * cols + gap * (cols - 1) + pad * 2);
            box = getLocalBounds().withSizeKeepingCentre (w, std::min (heightFor (rows), getHeight())).toFloat();
            auto r = box.toNearestInt().reduced (pad); titleArea = r.removeFromTop (headH).toFloat(); r.removeFromTop (gap * 2);
            const int colW = (r.getWidth() - gap * (cols - 1)) / cols;
            for (int i = 0; i < n; ++i) buttons[(size_t) i]->setBounds (r.getX() + (i / rows) * (colW + gap), r.getY() + (i % rows) * (kh + gap), colW, kh);
            return;
        }
        for (auto& b : buttons) b->getProperties().remove ("prvLeft");
        // (modern: keys tall enough for the label face at a readable size, and widths measured in that face)
        const float textH = std::max (20.0f, 24.0f * T.scale);   // (big, high-contrast words: the owner's preference)
        const int rowH = md ? (int) std::ceil (textH * 1.75f) : (int) (px * 11), gap = (int) std::max (md ? 6.0f : 2.0f, px * 1.5f);
        auto widthOf = [&] (const juce::String& t)
        {
            if (! md) return (int) PixelFont::textWidth (t, px);
            const auto caps = T.caps (t);   // (as the key writes it: POLAR's caps, with its letter spacing)
            return (int) std::ceil (juce::GlyphArrangement::getStringWidth (T.label (textH), caps) * 1.1f + T.letterSpacing * textH * (float) caps.length());
        };
        for (auto& b : buttons) b->getProperties().set ("prvTextH", md ? textH : 0.0f);   // (the keys' words at the size measured here)
        int widest = widthOf (title);
        for (auto& b : buttons) widest = std::max (widest, widthOf (b->getButtonText()));
        const int n = (int) buttons.size();
        const int itemW = widest + (md ? (int) (textH * 3.0f) : (int) (px * 16));
        // too tall for the window: two columns (the text stays full size)
        const auto heightFor = [&] (int rows) { return rowH * (1 + rows) + gap * ((md ? 5 : 3) + rows); };
        const int cols = (heightFor (n) > getHeight() - gap * 4 && n > 4) ? 2 : 1;
        const int rows = (n + cols - 1) / cols;
        const int w = std::min (getWidth() - gap * 4, itemW * cols + gap * (cols - 1));
        const int h = heightFor (rows);
        box = getLocalBounds().withSizeKeepingCentre (w, h).toFloat();
        auto r = box.toNearestInt().reduced (md ? gap * 3 : gap * 2);
        titleArea = r.removeFromTop (rowH).toFloat();
        r.removeFromTop (gap);
        const int colW = (r.getWidth() - gap * (cols - 1)) / cols;
        for (int i = 0; i < n; ++i)
        {
            const int c = i / rows, row = i % rows;
            buttons[(size_t) i]->setBounds (r.getX() + c * (colW + gap), r.getY() + row * (rowH + gap), colW, rowH);
        }
    }
    // (Beta 2) the keyboard: UP / DOWN (and TAB / SHIFT-TAB) move a highlight over the answers; RETURN or SPACE chooses it (only
    // once a key has put the highlight on one); ESC cancels. No digit shortcuts: a tracker user's typing must never pick an
    // answer. Only while it is up: the tracker's keys are untouched.
    bool keyPressed (const juce::KeyPress& k) override
    {
        const int n = (int) buttons.size();
        if (k == juce::KeyPress::escapeKey) { if (scrolls && find.isNotEmpty()) look ({}); else finish (-1); return true; }
        auto move = [&] (int d)
        {
            int c = cursor < 0 ? (d > 0 ? 0 : n - 1) : (cursor + d + n) % n;
            for (int i = 0; scrolls && i < n && c < n - 1 && ! matches (c); ++i) c = (c + d + n) % n;
            highlight (c);
        };
        if (scrolls)
        {
            const auto ch = k.getTextCharacter(); const int page = std::max (1, view.getHeight() / std::max (1, rowStep) - 1);
            if (k.isKeyCode (juce::KeyPress::pageDownKey) || k.isKeyCode (juce::KeyPress::pageUpKey)) { const int d = k.isKeyCode (juce::KeyPress::pageDownKey) ? 1 : -1; for (int i = 0; i < page; ++i) { const int was = cursor; move (d); if (cursor == n - 1 || (d < 0 && was >= 0 && cursor > was)) { move (-d); break; } } return true; }
            if (k.isKeyCode (juce::KeyPress::homeKey)) { cursor = -1; move (1); return true; }
            if (k.isKeyCode (juce::KeyPress::endKey)) { cursor = n - 1; move (-1); return true; }
            if (k.isKeyCode (juce::KeyPress::backspaceKey)) { look (find.dropLastCharacters (1)); return true; }
            // (typing only narrows the list: it never picks anything)
            if (ch > ' ' && ! k.getModifiers().isCommandDown() && ! k.getModifiers().isCtrlDown()) { look (find + juce::String::charToString (ch)); return true; }
            if (ch == ' ' && find.isNotEmpty() && cursor < 0) { look (find + " "); return true; }
        }
        if (k.isKeyCode (juce::KeyPress::downKey) || (k.isKeyCode (juce::KeyPress::tabKey) && ! k.getModifiers().isShiftDown())) { move (1); return true; }
        if (k.isKeyCode (juce::KeyPress::upKey) || (k.isKeyCode (juce::KeyPress::tabKey) && k.getModifiers().isShiftDown())) { move (-1); return true; }
        if ((k.isKeyCode (juce::KeyPress::returnKey) || k.isKeyCode (juce::KeyPress::spaceKey)) && cursor >= 0)
        { finish (cursor == n - 1 ? -1 : cursor); return true; }
        return true;   // (nothing else while it's up)
    }
    // (PW.12) the scrolling list
    bool scrolling() const { return scrolls; }
    juce::Rectangle<int> answerBounds (int i) const { return buttons[(size_t) i]->getBounds(); }   // (tests: inside the list)
    int  shownAnswers() const { int c = 0; for (int i = 0; i < numAnswers(); ++i) c += matches (i); return c; }
    void look (const juce::String& words) { find = words; cursor = -1; for (auto& b : buttons) b->setToggleState (false, juce::dontSendNotification); view.setViewPosition (0, 0); resized(); repaint(); }
    juce::Viewport view;
    int highlighted() const { return cursor; }   // (tests)
    const juce::String& question() const { return title; }   // (tests)
    juce::StringArray answers() const { juce::StringArray a; for (size_t i = 0; i + 1 < buttons.size(); ++i) a.add (buttons[i]->getButtonText()); return a; }   // (tests; CANCEL left out)
    // (Production Workflow item 18, PG-032) the panel itself (title and answers), in the parent's coordinates: what the window must
    // never paint over (its focus line is painted over the children)
    juce::Rectangle<int> panelInParent() const { return isVisible() ? box.toNearestInt().expanded (2) + getPosition() : juce::Rectangle<int>(); }
    void mouseDown (const juce::MouseEvent& e) override { if (! box.contains (e.position)) finish (-1); }

private:
    juce::String title;
    std::vector<std::unique_ptr<PixButton>> buttons;
    std::function<void (int)> onDone;
    juce::Rectangle<float> box, titleArea;
    juce::Component holder; juce::Rectangle<int> findArea; juce::String find; bool scrolls = false; int rowStep = 1;
    bool matches (int i) const { if (find.trim().isEmpty()) return true; const auto t = buttons[(size_t) i]->getButtonText(); for (const auto& w : juce::StringArray::fromTokens (find.trim(), " ", {})) if (! t.containsIgnoreCase (w)) return false; return true; }
    int cursor = -1;   // the answer the keyboard is on (-1: none yet - nothing drawn differently until a key moves it)
    void highlight (int i)
    {
        cursor = i;
        for (int k = 0; k < (int) buttons.size(); ++k) buttons[(size_t) k]->setToggleState (k == cursor, juce::dontSendNotification);
        if (scrolls && i >= 0 && i < numAnswers()) { const auto b = buttons[(size_t) i]->getBounds(); if (b.getY() < view.getViewPositionY()) view.setViewPosition (0, b.getY()); else if (b.getBottom() > view.getViewPositionY() + view.getHeight()) view.setViewPosition (0, b.getBottom() - view.getHeight()); }
    }
    void finish (int answer)
    {
        cursor = -1;
        setVisible (false);
        auto f = std::move (onDone);
        onDone = nullptr;
        if (f) f (answer);
    }
};

// ---- right-click menus: the window shows them as a ChoiceBox (the editor sets the hook)
struct MenuItem { juce::String name; std::function<void()> action; };
inline std::function<void (const juce::String&, const juce::StringArray&, std::function<void (int)>)>& menuHook()
{
    static std::function<void (const juce::String&, const juce::StringArray&, std::function<void (int)>)> hook;
    return hook;
}
inline void showMenu (const juce::String& title, std::vector<MenuItem> items)
{
    if (! menuHook() || items.empty()) return;
    juce::StringArray names;
    for (auto& i : items) names.add (i.name);
    auto shared = std::make_shared<std::vector<MenuItem>> (std::move (items));
    menuHook() (title, names, [shared] (int a) { if (a >= 0 && a < (int) shared->size() && (*shared)[(size_t) a].action) (*shared)[(size_t) a].action(); });
}
} // namespace prv::ui
