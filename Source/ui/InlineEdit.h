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
    auto ed = std::make_unique<juce::TextEditor>();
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
    e->setInputRestrictions (maxChars);
    e->setText (text, false);
    e->setBounds (area);
    e->getProperties().set ("prvInlineEdit", true);
    parent.addAndMakeVisible (e);
    juce::Component::SafePointer<juce::Component> safeParent (&parent);
    auto done = std::make_shared<bool> (false);
    auto finish = [e, safeParent, done, commit, maxChars, &slot] (bool keep)
    {
        if (*done) return;
        *done = true;
        const auto typed = capitalisedName (e->getText(), maxChars);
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
