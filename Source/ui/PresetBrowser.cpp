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
    if (PixelFont::polar && modern::live().polar())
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
    const float px = Theme::px;
    const bool modern = M::appliesTo (*this);
    const auto& T = M::live();
    const auto& pal = Theme::palFor (*this);
    const auto bounds = getLocalBounds().toFloat();
    if (modern) M::paint::plate (g, bounds, T);
    else
    {
        g.setColour (Theme::skin.bg);
        g.fillRect (bounds);
        Theme::bevel (g, bounds, false, std::max (1.0f, px * 0.5f), pal);
    }
    auto text = [&] (const juce::String& s, juce::Rectangle<float> r, juce::Colour col, bool big)
    {
        if (modern) M::paint::text (g, s, r, big ? T.label (std::min (r.getHeight() * 0.8f, px * 9.0f)) : T.mono (std::min (r.getHeight() * 0.85f, px * 8.0f)), col, juce::Justification::centredLeft);
        else PixelFont::drawLeft (g, s, r, big ? px * 1.25f : px, col);
    };
    const auto ink = modern ? T.text : pal.ink;
    const auto dim = modern ? T.muted : Theme::skin.dim;
    text (titleText, titleArea, ink, true);
    // the search
    if (modern) M::paint::well (g, searchArea, T, true);
    else { g.setColour (Theme::skin.bg.darker (0.3f)); g.fillRect (searchArea); Theme::bevel (g, searchArea, true, std::max (1.0f, px * 0.5f), pal); }
    text (queryText.isEmpty() ? juce::String ("TYPE TO SEARCH (NAME, STYLE, WHAT IT DOES)") : "SEARCH: " + queryText + "_", searchArea.reduced (px * 3, 0), queryText.isEmpty() ? dim : ink, false);
    text (juce::String (shown.size()) + " OF " + juce::String (items.size()) + (categoryText != "ALL" ? " IN " + categoryText : juce::String()), countArea, dim, false);
    // what the highlighted one does
    if (modern) M::paint::well (g, detailArea, T);
    else { g.setColour (Theme::skin.bg.darker (0.15f)); g.fillRect (detailArea); }
    const auto lines = juce::StringArray::fromLines (detailText());
    const float lh = px * 9.5f;
    auto r = detailArea.reduced (px * 3, px * 2);
    for (int i = 0; i < lines.size() && r.getHeight() >= lh; ++i)
    {
        // long lines wrap at the panel's width (whole words)
        const int perLine = std::max (10, (int) (r.getWidth() / (modern ? px * 4.4f : px * PixelFont::kCellW)));
        auto rest = lines[i];
        while (rest.isNotEmpty() && r.getHeight() >= lh)
        {
            int cut = rest.length() <= perLine ? rest.length() : rest.substring (0, perLine).lastIndexOfChar (' ');
            if (cut <= 0) cut = std::min (perLine, rest.length());
            text (rest.substring (0, cut), r.removeFromTop (lh), i == 0 ? ink : (lines[i].startsWith ("SUITS") || lines[i].startsWith ("+") ? dim : ink), false);
            rest = rest.substring (cut).trimStart();
        }
    }
}

void PresetBrowser::resized()
{
    if (PixelFont::polar && modern::live().polar())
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
    const float px = Theme::px;
    const int gap = (int) std::max (2.0f, px * 1.5f);
    const int rowH = (int) (px * 11);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    auto r = getLocalBounds().reduced ((int) (px * 3));
    auto top = r.removeFromTop (rowH);
    closeBtn.setBounds (top.removeFromRight (charsW (12))); top.removeFromRight (gap * 2);
    if (groupBtn.isVisible()) { groupBtn.setBounds (top.removeFromRight (charsW (12))); top.removeFromRight (gap * 2); }
    titleArea = top.toFloat();
    r.removeFromTop (gap * 2);
    auto search = r.removeFromTop (rowH);
    countArea = search.removeFromRight (charsW (22)).toFloat().withTrimmedLeft ((float) gap * 2);
    searchArea = search.toFloat();
    r.removeFromTop (gap * 2);
    auto buttons = r.removeFromBottom (rowH);
    loadBtn.setBounds (buttons.removeFromLeft (charsW (8))); buttons.removeFromLeft (gap);
    if (auditionBtn.isVisible()) { auditionBtn.setBounds (buttons.removeFromLeft (charsW (10))); buttons.removeFromLeft (gap); }
    deleteBtn.setBounds (buttons.removeFromRight (charsW (12))); buttons.removeFromRight (gap);
    saveBtn.setBounds (buttons.removeFromRight (charsW (16)));
    r.removeFromBottom (gap * 2);
    detailArea = r.removeFromBottom ((int) (px * 9.5f * 4 + px * 6)).toFloat();
    r.removeFromBottom (gap * 2);
    catList.setBounds (r.removeFromLeft (std::min (charsW (18), r.getWidth() / 3)));
    r.removeFromLeft (gap * 2);
    list.setBounds (r);
    if (M::appliesTo (*this))
    {
        // (POLAR / MUTATOR) the panels' row size: whole rows of 28-33 units, the panels' text size
        const auto& T = M::live();
        for (auto* l : { &list, &catList })
        {
            const float h = (float) l->getHeight();
            const int rows = std::max (2, (int) std::floor (h / T.s (33) + 0.0001f));
            l->modernRowH = std::floor (juce::jlimit (T.s (28), T.s (33), (h - 1.0f) / (float) rows) * 8.0f) / 8.0f;
            l->modernTextPx = T.s (2.0f);   // (big, high-contrast list text)
        }
    }
    else { list.modernRowH = catList.modernRowH = -1; }
}
} // namespace prv::ui
