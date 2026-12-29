// Paula's Revenge - (Modulation V4, MOD-V4 C) a hosted plug-in's exposed parameters (PluginParamList.h)
#include "PluginParamList.h"
#include "../engine/DrumLab.h"
#include "../engine/DrumLabOps.h"
#include "DockField.h"
#include "../PluginWindowFront.h"
#include "BankEdit.h"
#include "modern/ModernTheme.h"
#include "modern/PolarGrid.h"

namespace prv::ui
{
void PluginParamList::lookAndFeelChanged()
{
    search.setColour (juce::TextEditor::backgroundColourId, pc (0xff15181d));
    search.setColour (juce::TextEditor::textColourId, pc (0xffffffff)); search.applyColourToAllText (pc (0xffffffff));
    search.setColour (juce::TextEditor::outlineColourId, pc (0xff3a4250));
}

PluginParamList::PluginParamList (PaulaProcessor& p) : proc (p)
{
    search.setTextToShowWhenEmpty ("SEARCH THE PLUG-IN'S PARAMETERS", juce::Colours::grey);
    lookAndFeelChanged();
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
        d.rotary = d.knob = d.nameBelow = true; d.arcColour = pc (0xff39c8f4); d.dialPx = 34.0f;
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
            if (! setHostedBase (proc, modTarget(), modParam (p), v, true)) inst->getParameters()[p]->setValueNotifyingHost (v);
            if (learn) restartLearn();   // (turned here, not in its window: never what LEARN takes)
        };
        d.onDoubleClick = [this, k] { const int p = dialParameter (k); if (auto* inst = instance(); inst != nullptr && p >= 0 && p < inst->getParameters().size()) dials[k]->setValue (inst->getParameters()[p]->getDefaultValue(), true); };
        d.onRightClick = [this, k] { showMenu (dials[k]->getName() + ": " + dials[k]->getLabel(), dialMenuItems (k)); };
        d.onRingDrag = [this, k] (float total, bool first) { const int p = dialParameter (k); return p >= 0 ? ringDragBank (proc, modTarget(), modParam (p), fullName (p), total, first) : juce::String(); };
        setModTarget (d, [this, k] (juce::Point<float>) { const int p = dialParameter (k); return p >= 0 ? ModTargetRef { modTarget(), modParam (p), fullName (p), {} } : ModTargetRef {}; });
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
        if (modParam (rows[(size_t) r]) < 0) return {};   // (a lane's: only its dials)
        return { modTarget(), modParam (rows[(size_t) r]), fullName (rows[(size_t) r]), list.getRowPosition (r, true) };
    });
    startTimerHz (30);
}

PluginParamList::~PluginParamList() { stopTimer(); learn = false; if (proc.pluginHost.paramWatch.learnFrom != nullptr) proc.pluginHost.paramWatch.learnFrom = nullptr; list.setModel (nullptr); }

void PluginParamList::setLane (int i, int l, int k)
{
    const int first = l * kDrumLaneParams + dpFx + k * kFxParams, t = lanePluginPlace (i, instrumentSlot (l, k));
    if (laneIns != i || laneAt != first) { cancelLearn(); laneIns = i; laneAt = first; }
    if (t != tgt) { cancelLearn(); tgt = t; picked = -1; }
    refresh();
}
int PluginParamList::modParam (int p) const
{
    if (laneIns < 0) return p;
    if (p >= 0) for (int k = 0; k < kHostDials; ++k) if (dialParameter (k) == p) return laneAt + k;
    return -1;
}

void PluginParamList::setTarget (int t)
{
    laneIns = -1;
    if (t == tgt) { refresh(); return; }
    cancelLearn();   // (another plug-in: never learned into this one's dial)
    tgt = t; picked = -1;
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
    if (laneIns >= 0) { const int l = laneAt / kDrumLaneParams, k = (laneAt % kDrumLaneParams - dpFx) / kFxParams; return drumLabAt (proc.song, laneIns) ? &proc.song.instruments[(size_t) laneIns].kit.get()->song.mixer.inst[l][k].dials : nullptr; }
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
    // (PW.9: looked for only when it isn't where it was - this runs for every dial at every look)
    const int i = x.id.empty() || PluginHost::parameterId (*inst, x.index).toStdString() == x.id ? x.index : PluginHost::parameterIndexForId (*inst, juce::String (x.id));
    return i >= 0 && i < inst->getParameters().size() ? i : -2;
}

juce::String PluginParamList::fullName (int p) const { auto* inst = instance(); return inst == nullptr ? juce::String() : inst->getName().toUpperCase() + ": " + PluginHost::parameterName (*inst, p); }

void PluginParamList::learnDial (int k)
{
    learnFor = learnFor == k ? -1 : k;
    if (learn != (learnFor >= 0)) setLearn (learnFor >= 0); else restartLearn();
    if (learnFor >= 0 && onOpenWindow) onOpenWindow();
    if (onStatus) onStatus (learnFor >= 0 ? "LEARN PARAM " + juce::String (k + 1) + ": MOVE A CONTROL IN THE PLUG-IN'S WINDOW (ESC OR ITS KEY AGAIN: CANCEL)" : juce::String ("LEARN OFF"));
    syncDials();
    repaint();
}

bool PluginParamList::cancelLearn()
{
    if (! learn && learnFor < 0) return false;
    setLearn (false);
    syncDials();
    repaint();
    return true;
}

void PluginParamList::pickForDial (int k)
{
    setListShown (true);
    if (learnFor != k) learnDial (k);
    if (onStatus) onStatus ("PARAM " + juce::String (k + 1) + ": CLICK A PARAMETER IN THE LIST, OR MOVE A CONTROL IN THE PLUG-IN'S WINDOW");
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
    if (laneIns >= 0)
    {
        // (a lane's dial is what is moved: another parameter on it takes the movement over, from its own value; the old one goes back to the value it swung from)
        const int t = modTarget(), par = laneAt + k, was = dialParameter (k); const float back = hostedBase (proc.song, t, par);
        const float from = inst != nullptr && h.used() ? juce::jlimit (0.0f, 1.0f, inst->getParameters()[p]->getValue()) : -1.0f; bool pool = false;
        for (const auto& m : proc.song.mixer.mods.mod) for (const auto& r : m.route) pool = pool || (r.valid() && r.target == t && r.param == par);
        proc.capturePluginStates(); if (pool) proc.history.wholeSong (label); else proc.history.instrument (laneIns, label, false);
        auto rebase = [&] (ModRoute& r) { if (from >= 0.0f && r.valid() && r.target == t && r.param == par) r.base = from; };
        proc.withLock ([&] { std::swap (const_cast<std::vector<HostDial>&> (*dialList()), next); for (auto& m : proc.song.mixer.mods.mod) for (auto& r : m.route) rebase (r); for (auto& in : proc.song.instruments) if (auto* b = in.bank.get()) for (auto& m : b->src) for (auto& r : m.route) rebase (r); });
        if (inst != nullptr && was >= 0 && was != p && back >= 0.0f) inst->getParameters()[was]->setValue (back);
    }
    else
    {
        if (tgt < kTotalSlots) proc.history.mixer (label, false); else proc.history.instrument (tgt - kAutoInstrumentBase, label, false);
        proc.withLock ([&] { std::swap (const_cast<std::vector<HostDial>&> (*dialList()), next); });
    }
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
    v.push_back ({ "PICK IT FROM THE LIST...", [safe, k] { if (safe) safe->pickForDial (k); } });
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
    const bool playing = modulationEngineRuns (proc), preview = BankPreview::get().live (proc, bankFor (modTarget()));   // (PW.12: stopped too - the plug-in's own parameter, as moved)
    for (int k = 0; k < kHostDials; ++k)
    {
        auto& d = *dials[k];
        const int p = dialParameter (k);
        d.setEnabled (p >= 0);
        d.setLabel (p >= 0 ? PluginHost::parameterName (*inst, p) : "PARAM " + juce::String (k + 1));
        dialLearn[k]->setToggleState (learnFor == k, juce::dontSendNotification);
        dialLearn[k]->setButtonText (learnFor == k ? "CANCEL" : p == -1 ? "LEARN" : "CHANGE");
        dialLearn[k]->setEnabled (inst != nullptr);
        if (p < 0) { d.setValue (0.0f); d.setMod (-1, -1, -1); d.setModSource ({}, {}, false, false); continue; }
        const float now = inst->getParameters()[p]->getValue(), base = hostedBase (proc.song, modTarget(), modParam (p));
        d.setValue (base >= 0.0f ? base : now);
        const auto br = bankReach (proc, modTarget(), modParam (p));
        if (base >= 0.0f) d.setMod (juce::jlimit (0.0f, 1.0f, base + br.lo), juce::jlimit (0.0f, 1.0f, base + br.hi), preview ? juce::jlimit (0.0f, 1.0f, base + br.now) : playing ? now : -2.0f);
        else d.setMod (-1, -1, -1);
        dressModKnob (proc, d, modTarget(), modParam (p));
        d.repaint();   // (its words: the plug-in may have changed them)
    }
}

void PluginParamList::setSearch (const juce::String& s) { search.setText (s, juce::sendNotification); refresh(); }

void PluginParamList::setLearn (bool on)
{
    learn = on;
    learnBtn.setToggleState (on, juce::dontSendNotification);
    restartLearn();
    auto& w = proc.pluginHost.paramWatch;
    w.learnFrom = on ? instance() : nullptr;
    if (! on) learnFor = -1;
    // (PW.7, D3) Esc cancels wherever the keyboard is, the plug-in's own editor included (the Mac; an editor in another process isn't seen: CANCEL)
    if (on) watchEscape ([safe = juce::Component::SafePointer<PluginParamList> (this)] { return safe != nullptr && safe->cancelLearn(); });
    else if (watching) watchEscape ({});
    watching = on;
    learnBtn.setButtonText (on ? "CANCEL" : "LEARN");
    if (onStatus) onStatus (on ? juce::String ("LEARN: MOVE A CONTROL IN THE PLUG-IN'S WINDOW - CANCEL OR ESC STOPS IT") : juce::String ("LEARN OFF"));
}

void PluginParamList::restartLearn()
{
    lastValues.clear(); heldFrom.clear(); restless.clear(); grabbed.clear();
    proc.pluginHost.paramWatch.grabs.clear();
    settle = 0; grace = 0;
}

bool PluginParamList::movedBySong (const PaulaProcessor& pr, int target, int param)
{
    if (! allRoutesOn (pr.song, target, param).empty() || automatedNow (pr, target, param)) return true;
    for (const auto& m : pr.song.mixer.mods.mod) if (m.on()) for (const auto& r : m.route) if (r.valid() && r.target == target && r.param == param) return true;
    for (const auto& ins : pr.song.mixer.instMacro) for (const auto& m : ins) for (const auto& r : m.route) if (r.valid() && r.target == target && r.param == param) return true;
    for (const auto& in : pr.song.instruments) for (const auto& k : in.knobs) if (k.target == target && k.param == param) return true;
    return false;
}

// the parameter moved by hand since LEARN was pressed: its index; -1 none yet; -2 several, no telling which
int PluginParamList::handMoved (juce::AudioPluginInstance& inst)
{
    const auto& ps = inst.getParameters();
    const int n = ps.size();
    auto& w = proc.pluginHost.paramWatch;
    if (w.learnFrom != &inst) { restartLearn(); w.learnFrom = &inst; }   // (it was loaded again)
    if (const bool pl = proc.player.isPlaying(); pl != wasPlaying) { wasPlaying = pl; settle = 0; }   // (started, stopped: what moves by itself changes)
    if ((int) lastValues.size() != n)
    {
        lastValues.resize ((size_t) n);
        for (int i = 0; i < n; ++i) lastValues[(size_t) i] = ps[i]->getValue();
        heldFrom = lastValues; restless.assign ((size_t) n, 0);
    }
    const auto before = lastValues;
    for (int i = 0; i < n; ++i) lastValues[(size_t) i] = ps[i]->getValue();

    // 1. what the plug-in says was grabbed, once it has moved
    for (const auto& e : w.grabs)
        if (e.kind == 1 && e.index >= 0 && e.index < n && std::find (grabbed.begin(), grabbed.end(), e.index) == grabbed.end())
        {
            grabbed.push_back (e.index);
            heldFrom[(size_t) e.index] = before[(size_t) e.index];
        }
    w.grabs.clear();
    if (! grabbed.empty())
    {
        int best = -1, moved = 0; float most = 0.0005f;
        for (int i : grabbed)
        {
            const float d = std::abs (lastValues[(size_t) i] - heldFrom[(size_t) i]);
            if (d > 0.0005f) ++moved;
            if (d > most) { most = d; best = i; }
        }
        return moved > 1 ? -2 : best;   // (an X / Y pad moves a pair, a preset many: never a guess which was meant)
    }

    // 2. a plug-in that never says: the one that moved, of those nothing else moves
    constexpr int kSettle = 10, kStill = 45, kGrace = 6;   // (a third of a second; a second and a half; a fifth)
    if (settle < kSettle) ++settle;
    int best = -1, moved = 0;
    for (int i = 0; i < n; ++i)
    {
        const auto k = (size_t) i;
        const bool stirred = std::abs (lastValues[k] - before[k]) > 1e-6f;
        if (stirred && (settle < kSettle || restless[k] > 0)) restless[k] = kStill;
        else if (restless[k] > 0) --restless[k];
        if (restless[k] > 0 || settle < kSettle) { heldFrom[k] = lastValues[k]; continue; }
        const float d = std::abs (lastValues[k] - heldFrom[k]);
        if (d <= 0.002f) continue;
        const bool meter = ((int) ps[i]->getCategory() >> 16) == 2;
        if (meter || ! ps[i]->isAutomatable() || movedBySong (proc, modTarget(), modParam (i))) { heldFrom[k] = lastValues[k]; continue; }
        ++moved; best = i;
    }
    if (moved == 0) { grace = 0; return -1; }
    if (++grace < kGrace) return -1;   // (its gesture may still be on its way)
    return moved == 1 ? best : -2;   // (several, however far each went: never a guess)
}

void PluginParamList::learned (int p)
{
    const int k = learnFor;
    picked = p;
    setLearn (false);
    if (k >= 0) assignDial (k, p);
    if (search.getText().isNotEmpty() && std::find (rows.begin(), rows.end(), p) == rows.end()) search.setText ({}, juce::dontSendNotification);
    refresh();
    if (k < 0 && onStatus) onStatus ("LEARNED: " + nameOf (p) + " - RIGHT-CLICK IT: MAP MODULATION OR AUTOMATE");
}

void PluginParamList::tickLearn()
{
    auto* inst = instance();
    if (inst == nullptr) { if (! rows.empty()) refresh(); return; }
    const auto& ps = inst->getParameters();
    if ((int) rows.size() == 0 && ps.size() > 0 && search.getText().isEmpty()) refresh();   // (it finished loading)
    if (learn) for (auto* c = getParentComponent(); c != nullptr && c->getParentComponent() != nullptr; c = c->getParentComponent()) if (! c->isVisible()) { cancelLearn(); break; }   // (its page left: never armed out of sight)
    if (learn)
    {
        const int p = handMoved (*inst);
        if (p >= 0) learned (p);
        else if (p == -2)
        {
            restartLearn();   // (still listening)
            if (onStatus) onStatus ("SEVERAL PARAMETERS MOVED AT ONCE: MOVE ONE CONTROL, OR PICK IT IN ALL PARAMETERS");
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

std::vector<MenuItem> PluginParamList::listMenuItems (int idx)   // (R03: chosen by hand, without LEARN)
{
    auto items = rowMenuItems (idx);
    juce::Component::SafePointer<PluginParamList> safe (this);
    if (dialList() != nullptr)
        for (int k = 0; k < kHostDials; ++k)
            if (dialParameter (k) != idx) items.push_back ({ "PUT IT ON DIAL " + juce::String (k + 1), [safe, k, idx] { if (safe) safe->assignDial (k, idx); } });
    return items;
}

std::vector<MenuItem> PluginParamList::rowMenuItems (int idx)
{
    std::vector<MenuItem> items;
    auto* inst = instance();
    if (inst == nullptr || idx < 0 || idx >= inst->getParameters().size()) return items;
    const juce::String name = inst->getName().toUpperCase() + ": " + PluginHost::parameterName (*inst, idx);
    juce::Component::SafePointer<PluginParamList> safe (this);
    const int t = modTarget(), par = modParam (idx);
    if (par < 0) return items;   // (a lane's: put it on a dial first)
    items = bankMenuItems (proc, t, par, name, [safe] (const juce::String& m) { if (safe) { if (safe->onStatus) safe->onStatus (m); safe->list.repaint(); } });
    items.push_back ({ "AUTOMATE (DRAW ITS ENVELOPE)", [safe, t, par] { if (safe && safe->onAutomate) safe->onAutomate (t, par); } });
    return items;
}

void PluginParamList::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) rows.size()) return;
    picked = rows[(size_t) row];
    if (e.mods.isPopupMenu()) showMenu (nameOf (picked), listMenuItems (picked));
    else if (learnFor >= 0) learned (picked);   // (R03: a dial waiting takes the row clicked)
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
    const bool mapped = ! allRoutesOn (proc.song, modTarget(), modParam (idx)).empty();
    g.setFont (T.label (10.0f).withHeight ((float) h * 0.62f));   // (big, high-contrast: the owner's preference)
    g.setColour (mapped ? T.mod : T.text);
    const auto tag = (automatedNow (proc, modTarget(), modParam (idx)) ? juce::String ("AUTO  ") : juce::String()) + routeTagText (proc.song, modTarget(), modParam (idx));
    g.drawFittedText (PluginHost::parameterName (*inst, idx) + (tag.isEmpty() ? juce::String() : "   " + tag), r.removeFromLeft (r.getWidth() * 0.68f).toNearestInt(), juce::Justification::centredLeft, 1);
    g.setColour (T.text.withAlpha (0.85f));
    g.drawFittedText (prm->getCurrentValueAsText().toUpperCase(), r.toNearestInt(), juce::Justification::centredRight, 1);
}

void PluginParamList::resized()
{
    if (modern::live().polar() && modern::appliesTo (*this))
    {
        // (PW.7) the approved AU/VST page: its name and keys along the top, five dials across it (LEARN under each); ALL PARAMETERS beside them
        namespace P = modern::polar; const auto& T = modern::live();
        auto r = getLocalBounds().toFloat().reduced (T.s (9), T.s (8));
        headArea = r.removeFromTop (T.s (29)); r.removeFromTop (T.s (5));
        auto h = headArea.withTrimmedRight (T.s (extraKeyW));
        allBtn.setBounds (h.removeFromRight ((float) P::keyW (T, allBtn.getButtonText())).toNearestInt()); h.removeFromRight (T.s (4));
        for (juce::Component* c : { (juce::Component*) &search, (juce::Component*) &learnBtn, (juce::Component*) &list }) c->setVisible (wide);
        listArea = {};
        if (wide)
        {
            listArea = r.getWidth() > T.s (820) ? r.removeFromRight (r.getWidth() * 0.44f) : r.removeFromBottom (r.getHeight() * 0.5f); if (r.getWidth() > T.s (400)) r.removeFromRight (T.s (8));
            auto top = listArea.removeFromTop (T.s (27)); listArea.removeFromTop (T.s (4));
            learnBtn.setBounds (top.removeFromRight ((float) P::keyW (T, learnBtn.getButtonText())).toNearestInt()); top.removeFromRight (T.s (4));
            search.setBounds (top.toNearestInt()); search.applyFontToAllText (T.label (P::css (13)));
            list.setRowHeight (T.si (28)); list.setBounds (listArea.toNearestInt());
        }
        dialsArea = r;
        auto a = r; a.removeFromBottom (T.s (18));   // (the hint)
        const float w = a.getWidth() / (float) kHostDials, lh = T.s (24);
        const float ch = std::min (a.getHeight(), P::cellH (P::dialMax(), T) + lh + T.s (8)), y0 = a.getY() + (a.getHeight() - ch) * 0.5f;
        for (int k = 0; k < kHostDials; ++k)
        {
            auto c = juce::Rectangle<float> (a.getX() + w * (float) k, y0, w, ch);
            dialLearn[k]->setBounds (c.removeFromBottom (lh).withSizeKeepingCentre (std::min (c.getWidth() - T.s (6), T.s (70)), lh).toNearestInt());
            c.removeFromBottom (T.s (4));
            dials[k]->dialLimit = P::dialMax(); dials[k]->setBounds (c.toNearestInt());
        }
        return;
    }
    for (auto& d : dials) d->dialLimit = 0;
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
    if (T.polar() && M::appliesTo (*this))
    {
        namespace P = M::polar;
        P::module (g, getLocalBounds().toFloat(), T);
        auto h = headArea.withRight ((float) allBtn.getX());
        const auto name = instance() != nullptr ? instance()->getName().toUpperCase() : juce::String ("AU/VST");
        M::paint::text (g, learnFor >= 0 ? "PARAM " + juce::String (learnFor + 1) + ": MOVE A CONTROL IN THE PLUG-IN'S WINDOW (ESC CANCELS)" : name + juce::String::fromUTF8 (" \xc2\xb7 HOSTED PARAMETER CONTROLS"), h, T.label (P::css (14)), learnFor >= 0 ? P::col::record : P::col::of (0x56cffa), juce::Justification::centredLeft);
        if (instance() == nullptr) { g.setColour (P::col::soft); g.setFont (T.label (P::css (13))); g.drawFittedText ("THE PLUG-IN'S PARAMETERS SHOW HERE ONCE IT HAS LOADED", dialsArea.toNearestInt().withHeight (T.si (24)), juce::Justification::centred, 1); }
        M::paint::text (g, juce::String::fromUTF8 ("FIVE ASSIGNABLE DIALS \xc2\xb7 LEARN, OR RIGHT-CLICK TO CHOOSE A PARAMETER \xc2\xb7 MODULATION AND AUTOMATION STAY IN PAULA"), dialsArea.withTop (dialsArea.getBottom() - T.s (18)), T.label (P::css (11)), P::col::soft, juce::Justification::centredLeft);
        if (wide) { g.setColour (P::col::input); g.fillRoundedRectangle (listArea, T.s (3)); g.setColour (P::col::inputEdge); g.drawRoundedRectangle (listArea.reduced (0.5f), T.s (3), 1.0f); }
        return;
    }
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), Theme::px * 2.0f);
    const float px = Theme::px;
    g.setColour (pc (0xff222932)); g.fillRoundedRectangle (dialsArea, px * 1.5f);
    g.setColour (pc (0xff42606c)); g.drawRoundedRectangle (dialsArea, px * 1.5f, 1.0f);
    M::paint::text (g, learnFor >= 0 ? "PARAM " + juce::String (learnFor + 1) + ": MOVE A CONTROL IN THE PLUG-IN'S WINDOW - ESC CANCELS" : juce::String ("ASSIGNABLE PLUG-IN DIALS"), dialsArea.withHeight (px * 10.0f), T.label (px * 6.6f / T.scale), T.text, juce::Justification::centred);
    if (instance() == nullptr)
    {
        g.setColour (T.text.withAlpha (0.6f));
        g.setFont (T.label (14.0f));
        g.drawFittedText ("THE PLUG-IN'S PARAMETERS SHOW HERE ONCE IT HAS LOADED", getLocalBounds().reduced ((int) (Theme::px * 4)), juce::Justification::centred, 2);
    }
}
} // namespace prv::ui
