// Paula's Revenge - a big-text question with a few answers, over the whole window
#pragma once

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
    ChoiceBox() { setWantsKeyboardFocus (true); setAlwaysOnTop (true); getProperties().set ("prvModern", true); }

    // shows it over `parent` (the whole of it); `done` gets the answer's index, or -1 (CANCEL / Esc)
    void show (juce::Component& parent, const juce::String& question, const juce::StringArray& answers, std::function<void (int)> done)
    {
        title = question;
        onDone = std::move (done);
        cursor = -1;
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
        if (k == juce::KeyPress::escapeKey) { finish (-1); return true; }
        auto move = [&] (int d) { highlight (cursor < 0 ? (d > 0 ? 0 : n - 1) : (cursor + d + n) % n); };
        if (k.isKeyCode (juce::KeyPress::downKey) || (k.isKeyCode (juce::KeyPress::tabKey) && ! k.getModifiers().isShiftDown())) { move (1); return true; }
        if (k.isKeyCode (juce::KeyPress::upKey) || (k.isKeyCode (juce::KeyPress::tabKey) && k.getModifiers().isShiftDown())) { move (-1); return true; }
        if ((k.isKeyCode (juce::KeyPress::returnKey) || k.isKeyCode (juce::KeyPress::spaceKey)) && cursor >= 0)
        { finish (cursor == n - 1 ? -1 : cursor); return true; }
        return true;   // (nothing else while it's up)
    }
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
    int cursor = -1;   // the answer the keyboard is on (-1: none yet - nothing drawn differently until a key moves it)
    void highlight (int i)
    {
        cursor = i;
        for (int k = 0; k < (int) buttons.size(); ++k) buttons[(size_t) k]->setToggleState (k == cursor, juce::dontSendNotification);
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
