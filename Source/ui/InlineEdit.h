// Twisted Tracker - a name edited where it stands (Beta 3: PG-002 / PG-003 / PG-006)
#pragma once

#include <JuceHeader.h>
#include "Widgets.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
// A text box over `area` of `parent`, holding `text` (all selected). Return, or a click anywhere else, keeps what was typed
// (`commit`); Esc leaves the name as it was. `slot` owns the box: the component that shows the name keeps one.
// (PG-004, as the owner defined it at checkpoint 4) Names: the first letter of each word is capitalised for you. A name you
// type with capitals of your own - "DnB Intro", "INTRO 2" - is kept exactly as typed: that is the manual override.
// The 21 original skins draw every name in capitals as they always have (their typeface has no small letters);
// MUTATOR shows the name as stored; POLAR sets its labels in capitals.
inline juce::String capitalisedName (const juce::String& typed, int maxChars)
{
    auto t = typed.trim().substring (0, maxChars).trimEnd();
    if (t != t.toLowerCase()) return t;   // (capitals of the user's own: kept)
    juce::String out; bool start = true;
    for (auto p = t.getCharPointer(); ! p.isEmpty(); ++p)
    {
        const juce::juce_wchar c = *p;
        out += start ? juce::CharacterFunctions::toUpperCase (c) : c;
        start = juce::CharacterFunctions::isWhitespace (c) || c == '-' || c == '_' || c == '/' || c == '(';
    }
    return out;
}
// a stored name as this skin shows it
inline juce::String shownName (const juce::String& stored)
{
    return Theme::skin.custom() ? modern::live().caps (stored) : stored.toUpperCase();
}

inline void openInlineEdit (std::unique_ptr<juce::TextEditor>& slot, juce::Component& parent, juce::Rectangle<int> area, const juce::String& text,
                            int maxChars, std::function<void (const juce::String&)> commit)
{
    slot.reset();
    // (PB-010, Test Build 4) Tab stays in the box: it used to go on to the pattern (the next track) or the next instrument page
    struct NameBox : juce::TextEditor
    {
        bool keyPressed (const juce::KeyPress& k) override { return k.getKeyCode() == juce::KeyPress::tabKey || juce::TextEditor::keyPressed (k); }
    };
    auto ed = std::make_unique<NameBox>();
    auto* e = ed.get();
    const bool modernSkin = modern::appliesTo (parent);
    const auto& sk = Theme::skin;
    const float h = (float) area.getHeight();
    e->setFont (modernSkin ? modern::live().mono (h / modern::live().scale * 0.62f)
                           : juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), std::max (9.0f, h * 0.78f), juce::Font::bold)));
    e->setColour (juce::TextEditor::backgroundColourId, sk.bg);
    e->setColour (juce::TextEditor::textColourId, sk.text);
    e->setColour (juce::TextEditor::highlightColourId, sk.hot.withAlpha (0.45f));
    e->setColour (juce::TextEditor::highlightedTextColourId, sk.text);
    e->setColour (juce::TextEditor::outlineColourId, sk.hot);
    e->setColour (juce::TextEditor::focusedOutlineColourId, sk.hot);
    e->setColour (juce::CaretComponent::caretColourId, sk.text);
    e->setBorder (juce::BorderSize<int> (0, std::max (1, (int) (h * 0.12f)), 0, 1));
    e->setIndents (1, 0);
    e->setJustification (juce::Justification::centredLeft);
    e->setMultiLine (false);
    e->setSelectAllWhenFocused (true);
    e->setText (text, false);
    e->setBounds (area);
    e->getProperties().set ("prvInlineEdit", true);
    parent.addAndMakeVisible (e);
    juce::Component::SafePointer<juce::Component> safeParent (&parent);
    auto done = std::make_shared<bool> (false);
    // (Beta 3.1) the capital goes in as you type, where you can see it: a small letter typed at the start of a word becomes
    // a capital there and then. The override: Backspace straight after one of those capitals takes it out and leaves the
    // rest of this name exactly as typed. (Beta 3 only capitalised when the name was kept, and only a name with no
    // capitals in it at all - so adding a word to "KICK" never got one.)
    struct Live : juce::TextEditor::InputFilter
    {
        int maxChars = 24, lastAuto = -1, len = 0; bool asTyped = false;
        juce::String filterNewText (juce::TextEditor& ed, const juce::String& in) override
        {
            const auto sel = ed.getHighlightedRegion();
            const int room = maxChars - (ed.getTotalNumChars() - sel.getLength());   // (the length limit, as setInputRestrictions had it)
            if (in.isEmpty()) return in;   // (a deletion comes through here too: onTextChange looks at it)
            juce::String t = in.removeCharacters ("\r\n").substring (0, std::max (0, room));
            lastAuto = -1;
            if (asTyped || t.length() != 1) return t;
            const int at = sel.getStart();
            const juce::juce_wchar ch = t[0], before = at >= 1 ? ed.getText()[at - 1] : (juce::juce_wchar) ' ';
            const bool wordStart = juce::CharacterFunctions::isWhitespace (before) || before == '-' || before == '_' || before == '/' || before == '(';
            if (wordStart && juce::CharacterFunctions::isLetter (ch) && juce::CharacterFunctions::isLowerCase (ch))
            {
                lastAuto = at;
                return juce::String::charToString (juce::CharacterFunctions::toUpperCase (ch));
            }
            return t;
        }
    };
    auto live = std::make_shared<Live>();
    live->maxChars = maxChars;
    live->len = text.length();
    e->setInputFilter (live.get(), false);
    e->onTextChange = [e, live]
    {
        const int n = e->getTotalNumChars();
        // (the capital just put in was deleted - Backspace straight after it: the override, this name is kept as typed)
        if (n == live->len - 1 && live->lastAuto >= 0 && e->getCaretPosition() == live->lastAuto) live->asTyped = true;
        if (n < live->len) live->lastAuto = -1;
        live->len = n;
    };
    auto finish = [e, safeParent, done, commit, maxChars, live, &slot] (bool keep)
    {
        if (*done) return;
        *done = true;
        const auto typed = live->asTyped ? e->getText().trim().substring (0, maxChars).trimEnd() : capitalisedName (e->getText(), maxChars);
        e->setVisible (false);
        if (keep && commit) commit (typed);
        // (the box can't be deleted from inside its own callback: once this event is over)
        juce::Component::SafePointer<juce::TextEditor> safeEd (e);
        juce::MessageManager::callAsync ([safeParent, safeEd, &slot] { if (safeParent != nullptr && safeEd != nullptr && slot.get() == safeEd.getComponent()) slot.reset(); });
        if (safeParent != nullptr) safeParent->repaint();
    };
    e->onReturnKey = [finish] { finish (true); };
    e->onEscapeKey = [finish] { finish (false); };
    e->onFocusLost = [finish] { finish (true); };
    slot = std::move (ed);
    e->grabKeyboardFocus();
    e->selectAll();
}
inline bool inlineEditOpen (const std::unique_ptr<juce::TextEditor>& slot) { return slot != nullptr && slot->isVisible(); }
} // namespace prv::ui
