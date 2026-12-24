// Paula's Revenge - (Modulation V4, MOD-V4 C) a hosted plug-in's exposed parameters (PluginParamList.h)
#include "PluginParamList.h"
#include "BankEdit.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
PluginParamList::PluginParamList (PaulaProcessor& p) : proc (p)
{
    search.setTextToShowWhenEmpty ("SEARCH THE PLUG-IN'S PARAMETERS", juce::Colours::grey);
    search.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff15181d));
    search.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    search.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff3a4250));
    search.onTextChange = [this] { refresh(); };
    addAndMakeVisible (search);
    learnBtn.setClickingTogglesState (false);
    learnBtn.onClick = [this] { setLearn (! learn); };
    learnBtn.setTooltip ("LEARN: MOVE A CONTROL IN THE PLUG-IN'S WINDOW AND IT IS PICKED HERE - THEN RIGHT-CLICK IT: MAP MODULATION OR AUTOMATE");
    addAndMakeVisible (learnBtn);
    list.setModel (this);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.setRowHeight ((int) std::round (Theme::px * 10.0f));
    addAndMakeVisible (list);
    startTimerHz (10);
}

PluginParamList::~PluginParamList() { stopTimer(); list.setModel (nullptr); }

void PluginParamList::setTarget (int t)
{
    if (t == tgt) { refresh(); return; }
    tgt = t; picked = -1; lastValues.clear();
    refresh();
}

juce::String PluginParamList::nameOf (int index) const
{
    auto* inst = instance();
    return inst != nullptr ? PluginHost::parameterName (*inst, index) : juce::String();
}

void PluginParamList::refresh()
{
    rows.clear();
    if (auto* inst = instance())
    {
        const auto want = search.getText().trim().toUpperCase();
        const int n = inst->getParameters().size();
        for (int i = 0; i < n; ++i)
            if (want.isEmpty() || PluginHost::parameterName (*inst, i).contains (want)) rows.push_back (i);
    }
    list.updateContent();
    if (picked >= 0)
        for (int r = 0; r < (int) rows.size(); ++r) if (rows[(size_t) r] == picked) { list.selectRow (r, true, true); break; }
    repaint();
}

void PluginParamList::setSearch (const juce::String& s) { search.setText (s, juce::sendNotification); refresh(); }

void PluginParamList::setLearn (bool on)
{
    learn = on;
    learnBtn.setToggleState (on, juce::dontSendNotification);
    lastValues.clear();
    if (onStatus) onStatus (on ? juce::String ("LEARN: MOVE A CONTROL IN THE PLUG-IN'S WINDOW") : juce::String ("LEARN OFF"));
}

void PluginParamList::tickLearn()
{
    auto* inst = instance();
    if (inst == nullptr) { if (! rows.empty()) refresh(); return; }
    const auto& ps = inst->getParameters();
    if ((int) rows.size() == 0 && ps.size() > 0 && search.getText().isEmpty()) refresh();   // (it finished loading)
    if (learn)
    {
        // the parameter that moved most since the last look (a control turned in its window) is picked
        if ((int) lastValues.size() != ps.size()) { lastValues.assign ((size_t) ps.size(), 0.0f); for (int i = 0; i < ps.size(); ++i) lastValues[(size_t) i] = ps[i]->getValue(); }
        else
        {
            int best = -1; float most = 0.0005f;
            for (int i = 0; i < ps.size(); ++i)
            {
                const float v = ps[i]->getValue(), d = std::abs (v - lastValues[(size_t) i]);
                lastValues[(size_t) i] = v;
                if (d > most) { most = d; best = i; }
            }
            if (best >= 0 && best != picked)
            {
                picked = best;
                if (search.getText().isNotEmpty() && std::find (rows.begin(), rows.end(), best) == rows.end()) search.setText ({}, juce::dontSendNotification);
                refresh();
                if (onStatus) onStatus ("LEARNED: " + nameOf (best) + " - RIGHT-CLICK IT: MAP MODULATION OR AUTOMATE");
            }
        }
    }
    list.repaint();   // (the values)
}

juce::StringArray PluginParamList::shownNames() const
{
    juce::StringArray s;
    if (auto* inst = instance()) for (int i : rows) s.add (PluginHost::parameterName (*inst, i));
    return s;
}

std::vector<MenuItem> PluginParamList::rowMenuItems (int idx)
{
    std::vector<MenuItem> items;
    auto* inst = instance();
    if (inst == nullptr || idx < 0 || idx >= inst->getParameters().size()) return items;
    const juce::String name = inst->getName().toUpperCase() + ": " + PluginHost::parameterName (*inst, idx);
    juce::Component::SafePointer<PluginParamList> safe (this);
    items = bankMenuItems (proc, tgt, idx, name, [safe] (const juce::String& m) { if (safe) { if (safe->onStatus) safe->onStatus (m); safe->list.repaint(); } });
    const int t = tgt;
    items.push_back ({ "AUTOMATE (DRAW ITS ENVELOPE)", [safe, t, idx] { if (safe && safe->onAutomate) safe->onAutomate (t, idx); } });
    return items;
}

void PluginParamList::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) rows.size()) return;
    picked = rows[(size_t) row];
    if (e.mods.isPopupMenu()) showMenu (nameOf (picked), rowMenuItems (picked));
}

void PluginParamList::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    namespace M = modern;
    const auto& T = M::live();
    auto* inst = instance();
    if (inst == nullptr || row < 0 || row >= (int) rows.size()) return;
    const int idx = rows[(size_t) row];
    if (idx >= inst->getParameters().size()) return;
    auto* prm = inst->getParameters()[idx];
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (2.0f, 1.0f);
    if (selected) { g.setColour (T.mod.withAlpha (0.25f)); g.fillRoundedRectangle (r, 3.0f); }
    const bool mapped = ! bankRoutesOn (proc.song, bankFor (tgt), tgt, idx).empty();
    g.setFont (T.label (10.0f).withHeight ((float) h * 0.62f));   // (big, high-contrast: the owner's preference)
    g.setColour (mapped ? T.mod : T.text);
    g.drawFittedText ((mapped ? "M  " : "   ") + PluginHost::parameterName (*inst, idx), r.removeFromLeft (r.getWidth() * 0.62f).toNearestInt(), juce::Justification::centredLeft, 1);
    g.setColour (T.text.withAlpha (0.85f));
    g.drawFittedText (prm->getCurrentValueAsText().toUpperCase(), r.toNearestInt(), juce::Justification::centredRight, 1);
}

void PluginParamList::resized()
{
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat().reduced (px);
    headArea = r.removeFromTop (px * 10.0f);
    auto h = headArea;
    learnBtn.setBounds (h.removeFromRight (px * 26.0f).reduced (px * 0.5f).toNearestInt());
    h.removeFromRight (px);
    search.setBounds (h.reduced (0, px * 0.5f).toNearestInt());
    search.applyFontToAllText (modern::live().label (10.0f).withHeight (std::max (16.0f, px * 6.5f)));
    r.removeFromTop (px);
    list.setRowHeight ((int) std::round (px * 11.0f));
    list.setBounds (r.toNearestInt());
}

void PluginParamList::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), Theme::px * 2.0f);
    if (instance() == nullptr)
    {
        g.setColour (T.text.withAlpha (0.6f));
        g.setFont (T.label (14.0f));
        g.drawFittedText ("THE PLUG-IN'S PARAMETERS SHOW HERE ONCE IT HAS LOADED", getLocalBounds().reduced ((int) (Theme::px * 4)), juce::Justification::centred, 2);
    }
}
} // namespace prv::ui
