// Paula's Revenge - (Modulation V4, MOD-V4 C) a hosted plug-in's exposed parameters (PluginParamList.h)
#include "PluginParamList.h"
#include "DockField.h"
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
    allBtn.setClickingTogglesState (false);
    allBtn.setTooltip ("EVERY PARAMETER THE PLUG-IN OFFERS, WITH A SEARCH");
    allBtn.onClick = [this] { setListShown (! wide); };
    addAndMakeVisible (allBtn);
    for (int k = 0; k < kHostDials; ++k)
    {
        dials[k] = std::make_unique<PixSlider> ("PARAM " + juce::String (k + 1));
        auto& d = *dials[k];
        d.rotary = d.knob = d.nameBelow = true; d.arcColour = juce::Colour (0xff39c8f4); d.dialPx = 34.0f;
        d.setName ("PARAM " + juce::String (k + 1));
        d.format = [this, k] (float v) -> juce::String
        {
            const int p = dialParameter (k);
            auto* inst = instance();
            if (p == -2) return "MISSING";
            if (inst == nullptr || p < 0 || p >= inst->getParameters().size()) return "UNASSIGNED";
            auto* prm = inst->getParameters()[p];
            const auto u = prm->getLabel();
            return (prm->getText (v, 24) + (u.isNotEmpty() ? " " + u : juce::String())).toUpperCase();
        };
        d.onChange = [this, k] (float v)
        {
            const int p = dialParameter (k);
            auto* inst = instance();
            if (inst == nullptr || p < 0 || p >= inst->getParameters().size()) return;
            // (something moves it: the value it swings from; else the plug-in's own control, as its window would set it)
            if (! setHostedBase (proc, tgt, p, v, true)) inst->getParameters()[p]->setValueNotifyingHost (v);
        };
        d.onDoubleClick = [this, k] { const int p = dialParameter (k); if (auto* inst = instance(); inst != nullptr && p >= 0 && p < inst->getParameters().size()) dials[k]->setValue (inst->getParameters()[p]->getDefaultValue(), true); };
        d.onRightClick = [this, k] { if (dialParameter (k) == -1) learnDial (k); else showMenu (dials[k]->getName() + ": " + dials[k]->getLabel(), dialMenuItems (k)); };
        d.onRingDrag = [this, k] (float total, bool first) { const int p = dialParameter (k); return p >= 0 ? ringDragBank (proc, tgt, p, fullName (p), total, first) : juce::String(); };
        setModTarget (d, [this, k] (juce::Point<float>) { const int p = dialParameter (k); return p >= 0 ? ModTargetRef { tgt, p, fullName (p), {} } : ModTargetRef {}; });
        addAndMakeVisible (d);
        dialLearn[k] = std::make_unique<PixButton> ("LEARN", true);
        dialLearn[k]->setClickingTogglesState (false);
        dialLearn[k]->setTooltip ("LEARN: THEN MOVE A CONTROL IN THE PLUG-IN'S WINDOW - THIS DIAL IS THAT PARAMETER");
        dialLearn[k]->onClick = [this, k] { learnDial (k); };
        addAndMakeVisible (*dialLearn[k]);
    }
    setModTarget (list, [this] (juce::Point<float> at) -> ModTargetRef
    {
        const int r = list.getRowContainingPosition ((int) at.x, (int) at.y);
        if (r < 0 || r >= (int) rows.size()) return {};
        return { tgt, rows[(size_t) r], fullName (rows[(size_t) r]), list.getRowPosition (r, true) };
    });
    startTimerHz (30);
}

PluginParamList::~PluginParamList() { stopTimer(); list.setModel (nullptr); }

void PluginParamList::setTarget (int t)
{
    if (t == tgt) { refresh(); return; }
    tgt = t; picked = -1; lastValues.clear(); learnFor = -1;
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

const std::vector<HostDial>* PluginParamList::dialList() const
{
    if (tgt >= 0 && tgt < kTotalSlots) return &proc.song.mixer.slot (tgt).dials;
    if (tgt >= kAutoInstrumentBase && tgt < kAutoInstrumentBase + kMaxInstruments) return &proc.song.instruments[(size_t) (tgt - kAutoInstrumentBase)].dials;
    return nullptr;
}

int PluginParamList::dialParameter (int k) const
{
    const auto* d = dialList();
    if (d == nullptr || k < 0 || k >= (int) d->size() || ! (*d)[(size_t) k].used()) return -1;
    auto* inst = instance();
    if (inst == nullptr) return -1;
    const auto& x = (*d)[(size_t) k];
    // by its ID, wherever the plug-in has it now; never another parameter that happens to sit at the old place
    const int i = x.id.empty() ? x.index : PluginHost::parameterIndexForId (*inst, juce::String (x.id));
    return i >= 0 && i < inst->getParameters().size() ? i : -2;
}

juce::String PluginParamList::fullName (int p) const { auto* inst = instance(); return inst == nullptr ? juce::String() : inst->getName().toUpperCase() + ": " + PluginHost::parameterName (*inst, p); }

void PluginParamList::learnDial (int k)
{
    learnFor = learnFor == k ? -1 : k;
    if (learn != (learnFor >= 0)) setLearn (learnFor >= 0); else lastValues.clear();
    if (learnFor >= 0 && onOpenWindow) onOpenWindow();
    if (onStatus) onStatus (learnFor >= 0 ? "LEARN PARAM " + juce::String (k + 1) + ": MOVE A CONTROL IN THE PLUG-IN'S WINDOW" : juce::String ("LEARN OFF"));
    syncDials();
}

void PluginParamList::assignDial (int k, int p)
{
    if (dialList() == nullptr || k < 0 || k >= kHostDials) return;
    auto* inst = instance();
    HostDial h;
    if (p >= 0 && inst != nullptr && p < inst->getParameters().size()) { h.index = p; h.id = PluginHost::parameterId (*inst, p).toStdString(); }
    auto next = *dialList();
    next.resize ((size_t) kHostDials);
    next[(size_t) k] = h;
    const juce::String label = h.used() ? "PARAM " + juce::String (k + 1) + " = " + PluginHost::parameterName (*inst, p) : "CLEAR PARAM " + juce::String (k + 1);
    if (tgt < kTotalSlots) proc.history.mixer (label, false); else proc.history.instrument (tgt - kAutoInstrumentBase, label, false);
    proc.withLock ([&] { std::swap (const_cast<std::vector<HostDial>&> (*dialList()), next); });
    if (onStatus) onStatus (h.used() ? label + " - RIGHT-CLICK IT OR DROP A TAB ON IT TO MODULATE IT" : label);
    syncDials();
}

std::vector<MenuItem> PluginParamList::dialMenuItems (int k)
{
    juce::Component::SafePointer<PluginParamList> safe (this);
    std::vector<MenuItem> v;
    const int p = dialParameter (k);
    if (p >= 0) v = rowMenuItems (p);
    v.push_back ({ "LEARN ANOTHER PARAMETER", [safe, k] { if (safe) safe->learnDial (k); } });
    v.push_back ({ "CLEAR THIS DIAL (ITS MODULATION IS KEPT)", [safe, k] { if (safe) safe->assignDial (k, -1); } });
    return v;
}

void PluginParamList::setListShown (bool on)
{
    if (on == wide) return;
    wide = on;
    allBtn.setToggleState (on, juce::dontSendNotification);
    resized(); repaint();
}

void PluginParamList::syncDials()
{
    auto* inst = instance();
    const bool playing = proc.player.isPlaying();
    for (int k = 0; k < kHostDials; ++k)
    {
        auto& d = *dials[k];
        const int p = dialParameter (k);
        d.setEnabled (p >= 0);
        d.setLabel (p >= 0 ? PluginHost::parameterName (*inst, p) : "PARAM " + juce::String (k + 1));
        dialLearn[k]->setToggleState (learnFor == k, juce::dontSendNotification);
        dialLearn[k]->setButtonText (learnFor == k ? "MOVE IT..." : p == -1 ? "LEARN" : "CHANGE");
        dialLearn[k]->setEnabled (inst != nullptr);
        if (p < 0) { d.setValue (0.0f); d.setMod (-1, -1, -1); d.setModSource ({}, {}, false, false); continue; }
        const float now = inst->getParameters()[p]->getValue(), base = hostedBase (proc.song, tgt, p);
        d.setValue (base >= 0.0f ? base : now);
        const auto br = bankReach (proc, tgt, p);
        if (base >= 0.0f) d.setMod (juce::jlimit (0.0f, 1.0f, base + br.lo), juce::jlimit (0.0f, 1.0f, base + br.hi), playing ? now : BankPreview::get().live (proc, bankFor (tgt)) ? juce::jlimit (0.0f, 1.0f, base + br.now) : -2.0f);
        else d.setMod (-1, -1, -1);
        dressModKnob (proc, d, tgt, p);
        d.repaint();   // (its words: the plug-in may have changed them)
    }
}

void PluginParamList::setSearch (const juce::String& s) { search.setText (s, juce::sendNotification); refresh(); }

void PluginParamList::setLearn (bool on)
{
    learn = on;
    learnBtn.setToggleState (on, juce::dontSendNotification);
    lastValues.clear();
    if (! on) learnFor = -1;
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
            if (best >= 0 && learnFor >= 0)
            {
                const int k = learnFor;
                picked = best; setLearn (false);
                assignDial (k, best);
                refresh();
            }
            else if (best >= 0 && best != picked)
            {
                picked = best;
                if (search.getText().isNotEmpty() && std::find (rows.begin(), rows.end(), best) == rows.end()) search.setText ({}, juce::dontSendNotification);
                refresh();
                if (onStatus) onStatus ("LEARNED: " + nameOf (best) + " - RIGHT-CLICK IT: MAP MODULATION OR AUTOMATE");
            }
        }
    }
    syncDials();
    if (wide) list.repaint();   // (the values)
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
    const bool mapped = ! allRoutesOn (proc.song, tgt, idx).empty();
    g.setFont (T.label (10.0f).withHeight ((float) h * 0.62f));   // (big, high-contrast: the owner's preference)
    g.setColour (mapped ? T.mod : T.text);
    const auto tag = (automatedNow (proc, tgt, idx) ? juce::String ("AUTO  ") : juce::String()) + routeTagText (proc.song, tgt, idx);
    g.drawFittedText (PluginHost::parameterName (*inst, idx) + (tag.isEmpty() ? juce::String() : "   " + tag), r.removeFromLeft (r.getWidth() * 0.68f).toNearestInt(), juce::Justification::centredLeft, 1);
    g.setColour (T.text.withAlpha (0.85f));
    g.drawFittedText (prm->getCurrentValueAsText().toUpperCase(), r.toNearestInt(), juce::Justification::centredRight, 1);
}

void PluginParamList::resized()
{
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat().reduced (px);
    // (its keys share the dials' title row while only the dials are shown: the height is the dials')
    headArea = wide ? r.removeFromTop (px * 10.0f) : r.withHeight (px * 10.0f);
    auto h = headArea;
    allBtn.setBounds (h.removeFromRight (px * 52.0f).reduced (px * 0.5f).toNearestInt());
    fitKeyText (allBtn);
    for (juce::Component* c : { (juce::Component*) &search, (juce::Component*) &learnBtn, (juce::Component*) &list }) c->setVisible (wide);
    if (wide)
    {
        learnBtn.setBounds (h.removeFromRight (px * 26.0f).reduced (px * 0.5f).toNearestInt());
        h.removeFromRight (px);
        search.setBounds (h.removeFromRight (std::min (h.getWidth() * 0.6f, px * 130.0f)).reduced (0, px * 0.5f).toNearestInt());
        search.applyFontToAllText (modern::live().label (10.0f).withHeight (std::max (16.0f, px * 6.5f)));
    }
    if (wide) r.removeFromTop (px);
    listArea = {};
    if (wide)
    {
        // (beside the dials where there is room for both, else under them)
        if (r.getWidth() > px * 260.0f) { listArea = r.removeFromRight (r.getWidth() * 0.5f); r.removeFromRight (px * 2.0f); }
        else { listArea = r.removeFromBottom (r.getHeight() * 0.5f); r.removeFromBottom (px * 2.0f); }
        list.setRowHeight ((int) std::round (px * 11.0f));
        list.setBounds (listArea.toNearestInt());
    }
    dialsArea = r;
    auto a = r.reduced (px * 2.0f);
    a.removeFromTop (px * 9.0f);   // (its title)
    const float learnH = px * 9.0f, w = a.getWidth() / (float) kHostDials, hh = std::min (a.getHeight(), px * 84.0f);
    for (int k = 0; k < kHostDials; ++k)
    {
        auto c = juce::Rectangle<float> (a.getX() + w * (float) k, a.getY(), w, hh).reduced (px, 0);
        dialLearn[k]->setBounds (c.removeFromBottom (learnH).withSizeKeepingCentre (std::min (c.getWidth(), px * 36.0f), learnH).toNearestInt());
        c.removeFromBottom (px);
        dials[k]->dialPx = juce::jlimit (12.0f, 34.0f, std::min (c.getWidth() / px * 0.8f, c.getHeight() / px - 19.0f));
        dials[k]->setBounds (c.toNearestInt());
    }
}

void PluginParamList::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), Theme::px * 2.0f);
    const float px = Theme::px;
    g.setColour (juce::Colour (0xff222932)); g.fillRoundedRectangle (dialsArea, px * 1.5f);
    g.setColour (juce::Colour (0xff42606c)); g.drawRoundedRectangle (dialsArea, px * 1.5f, 1.0f);
    M::paint::text (g, "ASSIGNABLE PLUG-IN DIALS", dialsArea.withHeight (px * 10.0f), T.label (px * 6.6f / T.scale), T.text, juce::Justification::centred);
    if (instance() == nullptr)
    {
        g.setColour (T.text.withAlpha (0.6f));
        g.setFont (T.label (14.0f));
        g.drawFittedText ("THE PLUG-IN'S PARAMETERS SHOW HERE ONCE IT HAS LOADED", getLocalBounds().reduced ((int) (Theme::px * 4)), juce::Justification::centred, 2);
    }
}
} // namespace prv::ui
