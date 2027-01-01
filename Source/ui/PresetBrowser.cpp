// Paula's Revenge - (Test Build 6, WP11) the preset browser (see PresetBrowser.h)
#include "PresetBrowser.h"
#include "modern/PolarPage.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
namespace M = modern;

PresetBrowser::PresetBrowser()
{
    setWantsKeyboardFocus (true);
    setTitle ("Preset browser");
    setDescription ("Search and load TABLE or FX presets");
    list.getNumRows = [this] { return (int) shown.size(); };
    list.getRowText = [this] (int r)
    {
        const auto* it = shownItem (r);
        if (it == nullptr) return juce::String();
        juce::String t = (it->mine ? "MY " : "") + it->name;
        if (it->badge.isNotEmpty()) t += "  [" + it->badge + "]";
        return t + "  - " + it->category;
    };
    list.isRowDim = [this] (int r) { const auto* it = shownItem (r); return it != nullptr && it->mine; };
    list.onClick = [this] (int r, const juce::MouseEvent&) { selectRow (r); };
    list.onDoubleClick = [this] (int r) { selectRow (r); loadSelected(); };
    catList.getNumRows = [this] { return catRows.size(); };
    catList.getRowText = [this] (int r) { return catRows[r]; };
    catList.onClick = [this] (int r, const juce::MouseEvent&) { setCategory (catRows[r]); };
    loadBtn.onClick = [this] { loadSelected(); };
    auditionBtn.onClick = [this] { auditionSelected(); };
    saveBtn.onClick = [this] { if (onSaveMine) onSaveMine(); };
    deleteBtn.onClick = [this] { if (const auto* it = selectedItem()) if (it->mine && onDelete) { const Item copy = *it; onDelete (copy); } };   // (a copy: the page refills the list)
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    groupBtn.onClick = [this] { setAllGroups (groupBtn.getToggleState()); };
    loadBtn.setTitle ("Load the highlighted preset");
    auditionBtn.setTitle ("Hear the highlighted preset in place");
    for (juce::Component* c : { (juce::Component*) &list, (juce::Component*) &catList, (juce::Component*) &loadBtn, (juce::Component*) &auditionBtn,
                                (juce::Component*) &saveBtn, (juce::Component*) &deleteBtn, (juce::Component*) &closeBtn, (juce::Component*) &groupBtn })
        addAndMakeVisible (c);
}

void PresetBrowser::open (const juce::String& title, std::vector<Item> all, juce::StringArray categories, bool audition, const juce::String& thisGroup)
{
    titleText = title;
    items = std::move (all);
    auditionOn = audition;
    thisGroupText = thisGroup;
    auditionBtn.setVisible (audition);
    groupBtn.setVisible (thisGroup.isNotEmpty());
    catRows.clear();
    catRows.add ("ALL");
    catRows.addArray (categories);
    catRows.add ("MINE");
    if (! catRows.contains (categoryText)) categoryText = "ALL";
    refilter();
    resized();
    repaint();
}

void PresetBrowser::setQuery (const juce::String& q) { queryText = q.toUpperCase().substring (0, 30); refilter(); repaint(); }
void PresetBrowser::setCategory (const juce::String& c) { categoryText = catRows.contains (c) ? c : juce::String ("ALL"); catList.selected = catRows.indexOf (categoryText); refilter(); repaint(); }
void PresetBrowser::setAllGroups (bool on) { allGroupsOn = on; groupBtn.setToggleState (on, juce::dontSendNotification); refilter(); repaint(); }

void PresetBrowser::refilter()
{
    const auto words = juce::StringArray::fromTokens (queryText.toLowerCase(), " ", "");
    shown.clear();
    for (int i = 0; i < (int) items.size(); ++i)
    {
        const auto& it = items[(size_t) i];
        if (categoryText == "MINE" ? ! it.mine : (categoryText != "ALL" && it.category != categoryText)) continue;
        if (thisGroupText.isNotEmpty() && ! allGroupsOn && it.group.isNotEmpty() && it.group != thisGroupText) continue;
        const auto hay = (it.name + " " + it.category + " " + it.description + " " + it.suits + " " + it.badge + " " + it.group).toLowerCase();
        bool ok = true;
        for (const auto& w : words) if (w.isNotEmpty() && ! hay.contains (w)) ok = false;
        if (ok) shown.push_back (i);
    }
    catList.selected = catRows.indexOf (categoryText);
    list.selected = shown.empty() ? -1 : juce::jlimit (0, (int) shown.size() - 1, std::max (0, list.selected));
    if (list.selected >= 0) list.ensureVisible (list.selected);
    deleteBtn.setEnabled (selectedItem() != nullptr && selectedItem()->mine);
    loadBtn.setEnabled (selectedItem() != nullptr);
    auditionBtn.setEnabled (selectedItem() != nullptr);
    list.repaint(); catList.repaint();
}

void PresetBrowser::selectRow (int row)
{
    list.selected = shown.empty() ? -1 : juce::jlimit (0, (int) shown.size() - 1, row);
    if (list.selected >= 0) list.ensureVisible (list.selected);
    deleteBtn.setEnabled (selectedItem() != nullptr && selectedItem()->mine);
    loadBtn.setEnabled (selectedItem() != nullptr);
    auditionBtn.setEnabled (selectedItem() != nullptr);
    list.repaint();
    repaint (detailArea.toNearestInt());
}

// (TB6 WP15, ASan: the page's answer refills the list - open() - so the callback gets a copy, never a reference into the list)
void PresetBrowser::loadSelected() { if (const auto* it = selectedItem()) if (onLoad) { const Item copy = *it; onLoad (copy); } }
void PresetBrowser::auditionSelected() { if (auditionOn) if (const auto* it = selectedItem()) if (onAudition) { const Item copy = *it; onAudition (copy); } }

juce::String PresetBrowser::detailText() const
{
    const auto* it = selectedItem();
    if (it == nullptr) return shown.empty() ? "NOTHING MATCHES - BACKSPACE OR ESC CLEARS THE SEARCH, OR PICK ALL" : juce::String();
    juce::String t = (it->mine ? "MY PRESET: " : "FACTORY: ") + it->name + "\n" + it->description;
    if (it->suits.isNotEmpty()) t += "\nSUITS: " + it->suits;
    if (it->badge.isNotEmpty()) t += "\n" + it->badge;
    return t;
}

bool PresetBrowser::keyPressed (const juce::KeyPress& k)
{
    const auto m = k.getModifiers();
    const int code = k.getKeyCode();
    if (code == juce::KeyPress::escapeKey) { if (queryText.isNotEmpty()) setQuery ({}); else if (onClose) onClose(); return true; }
    if (code == juce::KeyPress::returnKey) { loadSelected(); return true; }
    if (code == juce::KeyPress::upKey) { selectRow (list.selected - 1); return true; }
    if (code == juce::KeyPress::downKey) { selectRow (list.selected + 1); return true; }
    if (code == juce::KeyPress::pageUpKey) { selectRow (list.selected - 10); return true; }
    if (code == juce::KeyPress::pageDownKey) { selectRow (list.selected + 10); return true; }
    if (code == juce::KeyPress::backspaceKey) { if (queryText.isNotEmpty()) setQuery (queryText.dropLastCharacters (1)); return true; }
    if (m.isCommandDown() || m.isCtrlDown() || m.isAltDown()) return false;
    const auto c = k.getTextCharacter();
    if (c == ' ' && queryText.isEmpty()) { auditionSelected(); return true; }   // (Space with no search: AUDITION)
    if (juce::CharacterFunctions::isLetterOrDigit (c) || c == ' ' || c == '-' || c == '/' || c == '+' || c == '.')
    {
        setQuery (queryText + juce::String::charToString (c));
        return true;
    }
    return false;
}

void PresetBrowser::paint (juce::Graphics& g)
{
    // (PW.7) the approved lists page: a heading, the search, the styles, the presets, what the picked one does
    namespace P = modern::polar; const auto& T2 = modern::live();
    g.fillAll (T2.window); P::module (g, getLocalBounds().toFloat(), T2); P::pageTitle (g, titleArea, T2, titleText);
    P::field (g, searchArea, T2, queryText.isNotEmpty()); g.setFont (T2.label (P::css (14))); g.setColour (queryText.isEmpty() ? P::col::of (0x8296a6) : T2.text);
    g.drawText (queryText.isEmpty() ? juce::String ("TYPE TO SEARCH (NAME, STYLE, WHAT IT DOES)") : queryText + "_", searchArea.reduced (T2.s (10), 0), juce::Justification::centredLeft, true);
    modern::paint::text (g, juce::String (shown.size()) + " OF " + juce::String (items.size()) + (categoryText != "ALL" ? " IN " + categoryText : juce::String()), countArea, T2.label (P::css (12)), P::col::soft, juce::Justification::centredRight);
    P::field (g, detailArea, T2); auto r = detailArea.reduced (T2.s (10), T2.s (7)); const auto lines = juce::StringArray::fromLines (detailText());
    for (int i = 0; i < lines.size() && r.getHeight() > T2.s (12); ++i)
    {
        juce::AttributedString a; a.setText (lines[i]); a.setFont (T2.label (P::css (13.5f))); a.setColour (i == 0 ? P::col::of (0x6ad4f5) : lines[i].startsWith ("SUITS") || lines[i].startsWith ("+") ? P::col::soft : T2.text);
        juce::TextLayout tl; tl.createLayout (a, r.getWidth()); tl.draw (g, r); r.removeFromTop (tl.getHeight() + T2.s (4));
    }
    return;
}

void PresetBrowser::resized()
{
    namespace P = modern::polar; const auto& T2 = modern::live(); const int g7 = T2.si (7), kh = T2.si (30); list.modernRowH = catList.modernRowH = -1;
    auto a = getLocalBounds().reduced (T2.si (9), T2.si (8)); auto head = a.removeFromTop (kh); a.removeFromTop (g7);
    for (auto* b : { &closeBtn, &groupBtn }) if (b->isVisible()) { b->setBounds (head.removeFromRight (P::keyW (T2, b->getButtonText()))); head.removeFromRight (T2.si (5)); }
    countArea = head.removeFromRight (T2.si (230)).toFloat().withTrimmedRight (T2.s (8)); titleArea = head.toFloat();
    searchArea = a.removeFromTop (T2.si (35)).toFloat(); a.removeFromTop (g7);
    auto keys = a.removeFromBottom (kh); a.removeFromBottom (g7);
    for (auto* b : { &loadBtn, &auditionBtn }) if (b->isVisible()) { b->setBounds (keys.removeFromLeft (P::keyW (T2, b->getButtonText()))); keys.removeFromLeft (T2.si (5)); }
    for (auto* b : { &deleteBtn, &saveBtn }) { b->setBounds (keys.removeFromRight (P::keyW (T2, b->getButtonText()))); keys.removeFromRight (T2.si (5)); }
    detailArea = a.removeFromBottom (T2.si (92)).toFloat(); a.removeFromBottom (g7);
    catList.setBounds (a.removeFromLeft (std::max (T2.si (170), a.getWidth() / 5))); a.removeFromLeft (g7); list.setBounds (a);
    return;
}
} // namespace prv::ui
