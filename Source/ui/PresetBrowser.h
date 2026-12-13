// Paula's Revenge - (Test Build 6, WP11) the preset browser: one panel for the TABLE and the FX presets. Type to search (every
// word in the name, category, description or what it suits), pick a category (or MINE: your own, kept on this computer), see
// what the highlighted one does, then LOAD it - an independent copy the song owns, one undo step. AUDITION (an effect only)
// lets you hear one in place first: CLOSE puts the slot back as it was. SAVE AS MINE keeps what you have; DELETE MINE removes
// one of yours. The caller fills the list and does the loading: the browser never touches the song itself.
#pragma once

#include <JuceHeader.h>
#include "Panels.h"
#include "Widgets.h"
#include <functional>
#include <vector>

namespace prv::ui
{
class PresetBrowser : public juce::Component
{
public:
    struct Item
    {
        juce::String name, category, description, suits, badge;   // badge: "+1 MOD", "NEW COMMANDS", an effect's name ...
        juce::String group;                                        // (FX) the effect it is for: THIS EFFECT / ALL EFFECTS filtering
        bool mine = false;                                         // one of yours (else a factory one)
        int index = -1;                                            // the caller's own index into its list
    };

    PresetBrowser();
    // show these: a title, the items (factory first, then yours), the categories to offer (besides ALL and MINE)
    void open (const juce::String& title, std::vector<Item> items, juce::StringArray categories, bool canAudition, const juce::String& thisGroup = {});
    std::function<void (const Item&)> onLoad, onAudition, onDelete;
    std::function<void()> onSaveMine, onClose;   // onClose: CLOSE or ESC (the caller cancels an audition there)

    // ---- filtering (also for tests)
    void setQuery (const juce::String&);
    void setCategory (const juce::String&);      // "ALL", one of the categories, or "MINE"
    void setAllGroups (bool);                    // (FX) every effect's presets, or the slot's effect's only
    const juce::String& query() const { return queryText; }
    const juce::String& category() const { return categoryText; }
    bool allGroups() const { return allGroupsOn; }
    int shownCount() const { return (int) shown.size(); }
    const Item* shownItem (int row) const { return row >= 0 && row < (int) shown.size() ? &items[(size_t) shown[(size_t) row]] : nullptr; }
    int selectedRow() const { return list.selected; }
    void selectRow (int row);
    const Item* selectedItem() const { return shownItem (list.selected); }
    void loadSelected();
    void auditionSelected();
    juce::String detailText() const;             // what the highlighted one does (the panel's text)
    bool canAudition() const { return auditionOn; }
    juce::StringArray categoryRows() const { return catRows; }

    bool keyPressed (const juce::KeyPress&) override;
    void paint (juce::Graphics&) override;
    void resized() override;

    PixButton loadBtn { "LOAD" }, auditionBtn { "AUDITION" }, saveBtn { "SAVE AS MINE..." }, deleteBtn { "DELETE MINE" }, closeBtn { "CLOSE (ESC)" },
              groupBtn { "ALL EFFECTS", true };
    PixList list, catList;

private:
    void refilter();
    juce::String titleText, queryText, categoryText { "ALL" }, thisGroupText;
    bool auditionOn = false, allGroupsOn = false;
    std::vector<Item> items;
    std::vector<int> shown;
    juce::StringArray catRows;
    juce::Rectangle<float> titleArea, searchArea, detailArea, countArea;
};
} // namespace prv::ui
