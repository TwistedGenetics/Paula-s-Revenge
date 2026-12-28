// Paula's Revenge - (PW.6, the approved design) PROJECT MODULATION: every modulation in the song on one page, edited here. A group for each
// bank that moves something - instruments, mixer channels, PW.5's mixer bank - and one for the song's 32 older modulators; a row for each
// route: its source, what it moves, how far, polarity, trigger, on / off, what it is doing now, OPEN (its page) and REMOVE. Search, a
// filter, groups folded or open, + ADD ROUTE. A route switched off stays listed; a bank with no routes isn't.
#pragma once

#include <JuceHeader.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "DockField.h"
#include "ModDrop.h"
#include <set>

namespace prv::ui
{
// every control a bank could move now (its scope: the instrument's or the channel's), named as the interface names it
std::vector<ModTargetRef> bankTargets (PaulaProcessor&, int bank);

class ModMatrix : public juce::Component
{
public:
    static constexpr int kPool = 1000;       // (the group of the song's 32 modulators)
    enum class Filter { All, Instruments, Mixer, Legacy };
    explicit ModMatrix (PaulaProcessor&);
    void lookAndFeelChanged() override;   // (PW.9: its search box in the scheme's colours)
    ~ModMatrix() override;

    void refresh (bool force = false);       // follows the song (rebuilt only when its routes changed)
    void tick();                             // the LIVE bars
    void setSearch (const juce::String&);
    void setFilter (Filter);
    void setOpen (int bank, bool);           // a group folded or open
    void setAllOpen (bool);
    void showBank (int bank);                // open, and in view
    void addRouteMenu();

    struct Row { int bank = -1, source = -1, route = -1; };
    // (tests) what it lists, and a row's controls
    std::vector<Row> rowsShown() const;
    std::vector<int> banksShown() const { return groups; }
    juce::Component* rowControl (int row, const juce::String& name) const;   // "SOURCE", "DESTINATION", "AMOUNT", "POLARITY", "TRIGGER", "ON", "OPEN", "REMOVE"
    juce::String countText() const { return counts; }

    std::function<void (const juce::String&)> onStatus;
    std::function<void()> onClose, onSongModulators;                        // (SONG MODULATORS: the older modulators' own page)
    std::function<void (int bank, int source, int route)> onOpenRoute;
    std::function<void (const juce::String& label, bool merge, std::function<void (MixerSettings&)>)> editPool;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    PaulaProcessor& proc;
    juce::TextEditor search;
    DockField filterBox { "SHOW", DockField::Kind::Choice };
    PixButton addBtn { "+ ADD ROUTE" }, expandBtn { "EXPAND ALL" }, collapseBtn { "COLLAPSE ALL" }, songBtn { "SONG MODULATORS" }, closeBtn { "CLOSE" };
    juce::Viewport view;
    struct GroupHead; struct RouteLine;
    juce::Component list;
    std::vector<std::unique_ptr<juce::Component>> items;   // (heads and lines, top to bottom)
    std::vector<int> groups;
    std::set<int> folded;
    Filter filter = Filter::All;
    juce::String counts, key;
    juce::Rectangle<float> titleArea, polarBox, countArea;
    void say (const juce::String& s) { if (onStatus) onStatus (s); }
    juce::String songKey() const;
    void rebuild();
    void later (std::function<void()>);      // (an edit that takes its own row away)
};
} // namespace prv::ui
