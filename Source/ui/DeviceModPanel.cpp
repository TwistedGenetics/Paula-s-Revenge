// Paula's Revenge - (Test Build 6, WP8) a built-in effect's device modulation panel (see DeviceModPanel.h)
#include "DeviceModPanel.h"
#include "BankEdit.h"
#include "MixerPage.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"
#include "../engine/Modulation.h"

namespace prv::ui
{
namespace
{
    juce::String amountText (float a) { const int v = juce::roundToInt (a * 100); return (v > 0 ? "+" : "") + juce::String (v) + "%"; }
    juce::String pct (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; }
    // (the effect grid's cell, as WP4 sized it, for a dial of d units; D1: d adapts between kModDialMin and kModDialMax)
    float cellW (float px, float d = MixerPage::fxDialUnits) { return px * std::max (d / 0.9f + 6.0f, 38.0f); }
    float cellH (float px, float d = MixerPage::fxDialUnits) { return px * (d / 0.9f + 19.5f); }
}

DeviceModPanel::DeviceModPanel (PaulaProcessor& p, MixerPage& m) : proc (p), mixer (m)
{
    getProperties().set ("prvModern", true);
    for (int i = 0; i < (int) DeviceTab::Count; ++i)
    {
        tabBtn[i] = std::make_unique<PixButton> (deviceTabName ((DeviceTab) i), true);
        tabBtn[i]->setClickingTogglesState (false);
        tabBtn[i]->textScale = 0.8f;
        tabBtn[i]->onClick = [this, i] { selectTab ((DeviceTab) i); expandIfCramped(); };   // (item 1, option B)
        addChildComponent (*tabBtn[i]);
    }
    for (auto* b : { &bypassBtn, &modBtn, &foldBtn, &addBtn, &pageBtn, &moreBtn, &otherBtn }) { b->textScale = 0.8f; addChildComponent (*b); }
    otherBtn.setClickingTogglesState (false);
    otherBtn.onClick = [this] { showMenu ("MORE MODULATORS MOVING THIS EFFECT", moreMenuItems()); };
    moreBtn.setName ("EXPAND");
    moreBtn.onClick = [this] { if (onExpand) onExpand(); };   // (item 1, option B: the section on the whole FX page)
    bypassBtn.setClickingTogglesState (false);
    bypassBtn.onClick = [this]
    {
        const int md = modulator();
        if (md >= 0) setBypass (! proc.song.mixer.mods.mod[md].x.bypass);
    };
    modBtn.onClick = [this]
    {
        const int md = modulator();
        if (md < 0) return;
        juce::Component::SafePointer<DeviceModPanel> safe (this);
        std::vector<MenuItem> items;
        items.push_back ({ "OPEN MOD " + juce::String (md + 1) + " ON THE MODULATION PAGE", [safe, md] { if (safe && safe->onOpenModPage) safe->onOpenModPage (md); } });
        items.push_back ({ proc.song.mixer.mods.mod[md].x.bypass ? "SWITCH IT ON AGAIN" : "BYPASS IT", [safe, md] { if (safe) safe->setBypass (! safe->proc.song.mixer.mods.mod[md].x.bypass); } });
        items.push_back ({ "REMOVE IT FROM THIS EFFECT", [safe] { if (safe) safe->removeModulator(); } });
        showMenu ("MOD " + juce::String (md + 1) + " (" + juce::String (deviceTabName (curTab)) + ")", std::move (items));
    };
    foldBtn.onClick = [this] { setCollapsed (! folded); };
    addBtn.onClick = [this] { showAddMenu(); };
    pageBtn.onClick = [this] { if (onOpenModPage) onOpenModPage (-1); };
    gate = std::make_unique<GateStepEditor>();
    gate->onStatus = [this] (const juce::String& t) { say (t); };
    gate->onEdit = [this] (const juce::String& label, bool merge, std::function<void (FxSlot&)> fn)
    {
        const int slot = fxSlot;
        if (slot < 0) return;
        if (! merge) { mixer.editMixer (label.toUpperCase(), false, [&fn, slot] (MixerSettings& m) { fn (m.slot (slot)); }); return; }
        proc.history.mixer (label.toUpperCase(), true);
        proc.withLock ([&] { fn (proc.song.mixer.slot (slot)); });
    };
    addChildComponent (*gate);
    gateTabBtn.textScale = 0.8f;
    gateTabBtn.setClickingTogglesState (false);
    gateTabBtn.onClick = [this] { selectGateTab(); expandIfCramped(); };
    addChildComponent (gateTabBtn);
    graphView = std::make_unique<ModGraph>();
    graphView->onEdit = [this] (const juce::String& label, bool merge, std::function<void (Modulator&)> fn) { editMod (label, merge, fn); };
    graphView->onStatus = [this] (const juce::String& s) { say (s); };
    addChildComponent (*graphView);
    for (int i = 0; i < kKnobs; ++i)
    {
        knobs[i].s = std::make_unique<PixSlider> ("");
        auto& s = *knobs[i].s;
        s.rotary = true; s.knob = true;
        // (each change: history.mixer (label, merge = true) - a new undo step unless the last one is this knob's, under a second
        // old: so a drag is one step)
        s.onChange = [this, i] (float v) { if (knobs[i].set) knobs[i].set (v, true); };
        s.onRightClick = [this, i] { if (knobs[i].modParam >= 0 || knobs[i].route >= 0) showKnobMenu (i); };   // (D8: links too)
        addChildComponent (s);
    }
    for (int i = 0; i < kKeys; ++i)
    {
        keys[i].b = std::make_unique<PixButton> ("", true);
        keys[i].b->setClickingTogglesState (false);
        keys[i].b->textScale = 0.7f;
        keys[i].b->onClick = [this, i] { if (keys[i].click) keys[i].click(); };
        addChildComponent (*keys[i].b);
    }
}

DeviceModPanel::~DeviceModPanel() = default;

int DeviceModPanel::bodyUnits() { return (int) std::ceil (2.0f * cellH (1.0f) + 3.0f); }

int DeviceModPanel::preferredHeight() const
{
    const float px = Theme::px;
    const int head = (int) (px * 11);
    if (! anyShown()) return 0;
    return (int) (px * 4) + (folded ? head : head + (int) (px * 3) + (int) (px * (float) bodyUnits()));   // (+ the border's inset)
}

DeviceModPanel::Layout DeviceModPanel::plan (int W, int H) const
{
    // (D1, item 1) the knobs' dial adapts to the room, between kModDialMin and kModDialMax. Concept A first: the graph (at least
    // kGraphTopMinH) over knobs no smaller than the reference 12 units, on one or two rows. Then, the largest dial that keeps a
    // graph: over the knobs (one or two rows), at their left (two rows as before, one, three), over more rows (a narrow section
    // beside the effect's knobs), at the left of more. Then the same with the keys as one strip under the knobs instead of two to a
    // cell (a wide, short section). No room for a graph at any size: the knobs alone. Not even for them: none of them.
    const float px = Theme::px;
    const int gap = (int) std::max (2.0f, px * 1.5f);
    const bool hasGraph = graphView->mode() != ModGraph::Mode::None;
    int stripW = 0;
    for (int i = 0; i < nKeys; ++i) stripW += (int) (px * 5.2f * (float) keys[i].b->getButtonText().length() * 0.8f + px * 4) + (i > 0 ? gap : 0);
    const int stripH = (int) (px * 11) + gap;
    Layout out;
    auto spanW = [gap] (int n, int w) { return n * w + (n - 1) * gap; };
    auto attempt = [&] (Arr a, float d, int rws, bool strip)
    {
        if (out.arr != Arr::NoRoom || (strip && nKeys == 0)) return;
        const int cells = std::max (1, strip ? nKnobs : nKnobs + (nKeys + 1) / 2);
        if (rws > cells) return;
        const int w = (int) cellW (px, d), h = (int) cellH (px, d), cols = (cells + rws - 1) / rws;
        const int gw = std::max (spanW (cols, w), strip ? stripW : 0), gh = spanW (rws, h) + (strip ? stripH : 0);
        const bool ok = a == Arr::Top  ? gw <= W && H - gh - gap * 3 >= (int) (px * kGraphTopMinH)
                      : a == Arr::Side ? gh <= H && W - gw - gap * 3 >= (int) (px * kGraphMinW)
                                       : gw <= W && gh <= H;
        if (ok) out = { a, d, w, h, cols, rws, strip };
    };
    if (hasGraph)
    {
        for (float d = dialCap; d >= MixerPage::fxDialUnits - 0.01f; d -= 0.5f) { attempt (Arr::Top, d, 1, false); attempt (Arr::Top, d, 2, false); }
        for (float d = dialCap; d >= kModDialMin - 0.01f; d -= 0.5f)
        {
            attempt (Arr::Top, d, 1, false); attempt (Arr::Top, d, 2, false);
            attempt (Arr::Side, d, 2, false); attempt (Arr::Side, d, 1, false); attempt (Arr::Side, d, 3, false);
            for (int rws = 3; rws <= 6; ++rws) attempt (Arr::Top, d, rws, false);
            attempt (Arr::Side, d, 4, false); attempt (Arr::Side, d, 5, false);
        }
        for (float d = dialCap; d >= kModDialMin - 0.01f; d -= 0.5f)
            for (int rws = 1; rws <= 3; ++rws) { attempt (Arr::Top, d, rws, true); attempt (Arr::Side, d, rws, true); }
    }
    for (float d = dialCap; d >= kModDialMin - 0.01f; d -= 0.5f)
        for (int rws = 1; rws <= 6; ++rws) { attempt (Arr::Bare, d, rws, false); attempt (Arr::Bare, d, rws, true); }
    // a short section (the page has no more room): one row - the graph, the knobs that fit (the route's AMOUNT first), MORE... for
    // the rest on the MODULATION page. The largest dial that still shows four knobs (or all of them), else the smallest
    if (out.arr == Arr::NoRoom && nKnobs > 0)
    {
        const int moreW = (int) (px * 5.2f * 7 * 0.8f + px * 4);
        const int graphPart = hasGraph ? (int) (px * kGraphRowW) + gap * 3 : 0;
        for (float d = dialCap; d >= kModDialMin - 0.01f && out.arr == Arr::NoRoom; d -= 0.5f)
        {
            const int w = (int) cellW (px, d), h = (int) cellH (px, d);
            if (h > H) continue;
            const int fit = std::min (nKnobs, (W - graphPart - moreW - gap * 2 + gap) / (w + gap));
            if (fit >= std::min (nKnobs, 4) || (d < kModDialMin + 0.01f && fit >= 1)) out = { Arr::Row, d, w, h, fit, 1 };
        }
    }
    out.stripW = stripW;
    return out;
}

int DeviceModPanel::heightFor (int width) const
{
    // (D1) the height this section uses at this width: its controls laid out with all the height they could want - the graph at
    // kGraphMaxH over them where that's the plan - and never less than the page's minimum (preferredHeight)
    const float px = Theme::px;
    if (shownTabs.empty() || folded || modulator() < 0 || onGateTab()) return preferredHeight();
    const int gap = (int) std::max (2.0f, px * 1.5f);
    const auto lay = plan (width - (int) (px * 6), 100000);
    if (lay.arr == Arr::NoRoom) return preferredHeight();
    const int grid = lay.rows * lay.ch + (lay.rows - 1) * gap + (lay.strip ? (int) (px * 11) + gap : 0);
    const int body = lay.arr == Arr::Top ? (int) (px * kGraphMaxH) + gap * 3 + grid : grid;
    return std::max (preferredHeight(), (int) (px * 4) + (int) (px * 11) + (int) (px * 3) + body);
}

int DeviceModPanel::rowHeight() const
{
    const float px = Theme::px;
    if (shownTabs.empty() || folded) return preferredHeight();
    return std::min (preferredHeight(), (int) (px * 4) + (int) (px * 11) + (int) (px * 3) + (int) cellH (px, kModDialMin));
}

int DeviceModPanel::minimumHeight() const
{
    const float px = Theme::px;
    if (shownTabs.empty() || folded) return preferredHeight();
    const int gap = (int) std::max (2.0f, px * 1.5f);
    return std::min (preferredHeight(), (int) (px * 4) + (int) (px * 11) + (int) (px * 3) + 2 * (int) cellH (px, kModDialMin) + gap);
}

int DeviceModPanel::preferredWidth() const
{
    // the header's keys as resized() sizes them, with its gaps and the border's inset
    const float px = Theme::px;
    const int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars, float scale) { return (int) (px * 5.2f * chars * scale + px * 4); };
    int w = (int) (px * 6) + charsW (1, 1.0f) + gap;
    if (modBtn.isVisible()) w += charsW (6, 0.8f) + gap;
    if (bypassBtn.isVisible()) w += charsW (6, 0.8f) + gap * 2;
    if (gateShown) w += charsW (10, 0.8f) + gap * 2;
    for (auto t : shownTabs) w += charsW (tabBtn[(int) t]->getButtonText().length(), 0.8f) + gap;
    if (otherBtn.isVisible()) w += charsW (6, 0.8f) + gap;   // (item 33: MORE n)
    return w;
}

void DeviceModPanel::setCollapsed (bool f)
{
    if (f == folded) return;
    folded = f;
    refresh();
    if (auto* p = getParentComponent()) p->resized();   // (the page gives the room back)
}

void DeviceModPanel::setSlot (int s)
{
    if (s != fxSlot) { fxSlot = s; graphView->clear(); pinned = -1; }
    refresh();
}

int DeviceModPanel::modulator() const
{
    if (fxSlot < 0 || fxSlot >= kTotalSlots || (onGate && gateShown)) return -1;
    if (pinned >= 0)
    {
        const auto others = otherModulators();
        if (std::find (others.begin(), others.end(), pinned) != others.end()) return pinned;
    }
    return deviceModulator (proc.song.mixer.mods, fxSlot, curTab);
}

std::vector<int> DeviceModPanel::otherModulators() const
{
    std::vector<int> out;
    if (fxSlot < 0 || fxSlot >= kTotalSlots) return out;
    const auto& ms = proc.song.mixer.mods;
    const auto tabsNow = deviceTabs (proc.song.mixer.slot (fxSlot), fxSlot);
    for (int m = 0; m < kMods; ++m)
    {
        const auto& md = ms.mod[m];
        int mine[kModRoutes];
        if (! md.on() || deviceRoutes (md, fxSlot, mine) == 0) continue;
        bool onTab = false;
        for (auto t : tabsNow) onTab = onTab || deviceModulator (ms, fxSlot, t) == m;
        if (! onTab) out.push_back (m);
    }
    return out;
}

void DeviceModPanel::showOther (int mod)
{
    pinned = mod;
    if (mod >= 0) onGate = false;
    refresh();
}

std::vector<MenuItem> DeviceModPanel::moreMenuItems()
{
    juce::Component::SafePointer<DeviceModPanel> safe (this);
    std::vector<MenuItem> items;
    for (int m : otherModulators())
    {
        const auto& md = proc.song.mixer.mods.mod[m];
        items.push_back ({ "MOD " + juce::String (m + 1) + " (" + juce::String (modSourceName (md.source)) + ")" + (m == pinned ? " - SHOWN" : juce::String (" - EDIT IT HERE")),
                           [safe, m] { if (safe) { safe->showOther (m); safe->expandIfCramped(); } } });
    }
    items.push_back ({ "ALL 32 (AND WHAT MOVES WHAT): THE MODULATION PAGE", [safe] { if (safe && safe->onOpenModPage) safe->onOpenModPage (safe->pinned); } });
    return items;
}

void DeviceModPanel::selectTab (DeviceTab t)
{
    curTab = t;
    onGate = false;
    pinned = -1;   // (item 33: back from MORE to the tabs)
    refresh();
}

void DeviceModPanel::selectGateTab()
{
    onGate = true;
    pinned = -1;
    refresh();
}

void DeviceModPanel::say (const juce::String& s)
{
    lastStatus = s;
    if (onStatus) onStatus (s);
}

juce::String DeviceModPanel::capacityText() const
{
    return proc.song.mixer.mods.firstFree() < 0
         ? "ALL " + juce::String (kMods) + " MODULATORS ARE IN USE: FREE ONE ON THE MODULATION PAGE (NOTHING WAS TAKEN OVER)"
         : juce::String();
}

juce::String DeviceModPanel::paramName (int param) const
{
    if (fxSlot < 0) return "?";
    const auto& ps = fxParams (proc.song.mixer.slot (fxSlot).type);
    return param >= 0 && param < (int) ps.size() ? juce::String (ps[(size_t) param].name) : juce::String ("?");
}

int DeviceModPanel::notesTrack() const
{
    // a track's insert: that track (addDeviceModulator); an instrument's: any track (the ModEngine follows tracks' notes, not an
    // instrument's - NOTES FROM picks one; TB6 Phase 1 s4.2)
    return -1;
}

void DeviceModPanel::edit (const juce::String& label, bool merge, std::function<void (ModSettings&)> fn)
{
    if (! merge) { mixer.editMixer (label.toUpperCase(), false, [&fn] (MixerSettings& s) { fn (s.mods); }); refresh(); return; }
    proc.history.mixer (label.toUpperCase(), true);
    proc.withLock ([&] { fn (proc.song.mixer.mods); });
    refresh();
}

void DeviceModPanel::editMod (const juce::String& label, bool merge, std::function<void (Modulator&)> fn)
{
    const int m = modulator();
    if (m < 0) return;
    edit ("MOD " + juce::String (m + 1) + " " + label, merge, [m, fn] (ModSettings& s) { fn (s.mod[m]); });
}

bool DeviceModPanel::addModulator (int param, float amount)
{
    if (fxSlot < 0) return false;
    const auto& s = proc.song.mixer.slot (fxSlot);
    if (proc.song.mixer.mods.firstFree() < 0) { say (capacityText()); refresh(); return false; }
    const auto name = deviceRouteName (MixerPage::slotOwner (fxSlot).toStdString(), s.type, param);
    const int slot = fxSlot; const auto tab = curTab; const int track = notesTrack();
    auto copy = proc.song.mixer.mods;
    const int m = addDeviceModulator (copy, s, slot, tab, param, amount, track, name);
    if (m < 0) { say (juce::String (deviceTabName (tab)) + ": CAN'T ADD ONE HERE"); return false; }
    // (Production Workflow item 32, owner: "the source of note triggering should be set to auto") on an instrument's insert, a new
    // modulator that follows notes starts on AUTO - that instrument's notes, on any track it plays on, and from the keys
    const auto place = slotPlace (slot);
    const int autoInstr = place.owner == SlotOwner::Instrument && modFollowsNotes (copy.mod[m].source) ? place.index : -1;
    edit (juce::String (deviceTabName (tab)) + " ADDED (MOD " + juce::String (m + 1) + ")", false,
          [slot, tab, param, amount, track, name, sl = s, autoInstr] (ModSettings& ms)
          {
              const int k = addDeviceModulator (ms, sl, slot, tab, param, amount, track, name);
              if (k >= 0 && autoInstr >= 0) ms.mod[k].x.notesInstr = autoInstr;
          });
    say (juce::String (deviceTabName (tab)) + " IS MOD " + juce::String (m + 1) + ": IT MOVES " + paramName (param));
    return true;
}

void DeviceModPanel::removeModulator()
{
    const int m = modulator();
    if (m < 0) return;
    const int slot = fxSlot;
    const bool kept = routesElsewhere (proc.song.mixer.mods.mod[m], slot) > 0;
    edit ("MOD " + juce::String (m + 1) + " OFF THIS EFFECT", false, [m, slot] (ModSettings& ms) { removeDeviceModulator (ms, m, slot); });
    say (kept ? "MOD " + juce::String (m + 1) + " NO LONGER MOVES THIS EFFECT (KEPT: IT STILL MOVES OTHER CONTROLS)"
              : "MOD " + juce::String (m + 1) + " REMOVED AND FREE AGAIN");
}

bool DeviceModPanel::addTarget (int param)
{
    const int m = modulator();
    if (m < 0 || fxSlot < 0) return false;
    const auto& s = proc.song.mixer.slot (fxSlot);
    const auto name = deviceRouteName (MixerPage::slotOwner (fxSlot).toStdString(), s.type, param);
    auto probe = proc.song.mixer.mods.mod[m];
    const int r = addDeviceRoute (probe, fxSlot, param, 0.5f, name);
    if (r == -2) { say ("MOD " + juce::String (m + 1) + " ALREADY MOVES " + paramName (param)); return false; }
    if (r < 0) { say ("MOD " + juce::String (m + 1) + " HAS 8 TARGETS ALREADY - REMOVE ONE FIRST"); return false; }
    const int slot = fxSlot;
    edit ("MOD " + juce::String (m + 1) + " TARGET ADDED", false, [m, slot, param, name] (ModSettings& ms) { addDeviceRoute (ms.mod[m], slot, param, 0.5f, name); });
    say ("MOD " + juce::String (m + 1) + " ALSO MOVES " + paramName (param));
    return true;
}

void DeviceModPanel::setRouteAmount (int k, float a, bool merge)
{
    if (k < 0 || k >= kModRoutes) return;
    a = juce::jlimit (-1.0f, 1.0f, a);
    editMod ("AMOUNT " + juce::String (k + 1), merge, [k, a] (Modulator& md) { md.route[k].amount = a; });
}

void DeviceModPanel::invertRoute (int k)
{
    if (k < 0 || k >= kModRoutes) return;
    editMod ("AMOUNT " + juce::String (k + 1) + " INVERTED", false, [k] (Modulator& md) { md.route[k].amount = -md.route[k].amount; });
}

void DeviceModPanel::removeRoute (int k)
{
    const int m = modulator();
    if (m < 0 || k < 0 || k >= kModRoutes) return;
    const int slot = fxSlot;
    // the last route to this effect: the same as REMOVE (kept only if it moves something else)
    int mine[kModRoutes];
    if (deviceRoutes (proc.song.mixer.mods.mod[m], slot, mine) <= 1) { removeModulator(); return; }
    editMod ("TARGET REMOVED", false, [k] (Modulator& md)
    {
        for (int j = k; j + 1 < kModRoutes; ++j) md.route[j] = md.route[j + 1];   // (the rest move up, as on the MODULATION page)
        md.route[kModRoutes - 1] = ModRoute {};
    });
}

void DeviceModPanel::setBypass (bool b)
{
    editMod (b ? "BYPASSED" : "ON AGAIN", false, [b] (Modulator& md) { md.x.bypass = b; });
    const int m = modulator();
    if (m >= 0) say ("MOD " + juce::String (m + 1) + (b ? " BYPASSED: IT MOVES NOTHING UNTIL SWITCHED ON (ITS ROUTES ARE KEPT)" : " ON AGAIN"));
}

void DeviceModPanel::setParam (int i, float v, bool merge)
{
    const int m = modulator();
    if (m < 0 || i < 0 || i >= kModParams) return;
    const auto& ps = modParams (proc.song.mixer.mods.mod[m].source);
    const juce::String name = i < (int) ps.size() ? juce::String (ps[(size_t) i].name) : juce::String (i + 1);
    v = juce::jlimit (0.0f, 1.0f, v);
    editMod (name, merge, [i, v] (Modulator& md) { md.p[i] = v; });
}

void DeviceModPanel::setExt (const juce::String& label, std::function<void (ModExt&)> fn, bool merge)
{
    editMod (label, merge, [fn] (Modulator& md) { fn (md.x); });
}

void DeviceModPanel::setTrigger (int mode)
{
    const int m = modulator();
    if (m < 0) return;
    const auto src = proc.song.mixer.mods.mod[m].source;
    const int retrigParam = src == ModSource::Lfo ? 3 : src == ModSource::Stepper ? 3 : src == ModSource::Mseg ? 3 : -1;
    if (retrigParam < 0) return;
    const char* names[] = { "FREE", "RETRIG", "ONE-SHOT" };
    mode = juce::jlimit (0, 2, mode);
    if (src == ModSource::Mseg && mode == 2) mode = 1;   // (an MSEG without LOOP is already once through)
    editMod (juce::String ("TRIGGER ") + names[mode], false, [mode, retrigParam] (Modulator& md)
    {
        md.p[retrigParam] = mode >= 1 ? 1.0f : 0.0f;
        if (md.source != ModSource::Mseg) md.x.oneShot = mode == 2;
    });
}

void DeviceModPanel::setEnvType (bool mseg)
{
    const int m = modulator();
    if (m < 0) return;
    editMod (mseg ? "MSEG" : "ADSR", false, [mseg] (Modulator& md)
    {
        const float notes = md.p[4];   // (ENV's and MSEG's NOTES FROM are both control 5)
        const int autoInstr = md.x.notesInstr;   // (item 32: AUTO kept too)
        initModulator (md, mseg ? ModSource::Mseg : ModSource::Env);   // (its routes kept)
        md.p[4] = notes;
        md.x.notesInstr = autoInstr;
        if (mseg) { modDefaultShape (md.x, ModSource::Mseg); md.x.sustainPt = -1; }
        else { md.x = ModExt {}; md.x.notesInstr = autoInstr; }
    });
}

void DeviceModPanel::showAddMenu()
{
    if (fxSlot < 0) return;
    const auto type = proc.song.mixer.slot (fxSlot).type;
    const int m = modulator();
    juce::Component::SafePointer<DeviceModPanel> safe (this);
    std::vector<MenuItem> items;
    for (int param : deviceTargets (type))
    {
        if (m >= 0)
        {
            bool has = false;
            for (const auto& r : proc.song.mixer.mods.mod[m].route) has |= r.valid() && r.target == fxSlot && r.param == param;
            if (has) continue;
        }
        items.push_back ({ paramName (param), [safe, param, m] { if (safe) { if (m >= 0) safe->addTarget (param); else safe->addModulator (param); safe->expandIfCramped(); } } });
    }
    if (items.empty()) { say ("IT MOVES EVERY CONTROL OF THIS EFFECT ALREADY"); return; }
    showMenu (m >= 0 ? "WHAT ELSE SHOULD MOD " + juce::String (m + 1) + " MOVE?" : "WHAT SHOULD " + juce::String (deviceTabName (curTab)) + " MOVE?", std::move (items));
}

void DeviceModPanel::showRouteMenu (int k)
{
    const int m = modulator();
    if (m < 0 || k < 0) return;
    const auto& r = proc.song.mixer.mods.mod[m].route[k];
    if (! r.valid()) return;
    juce::Component::SafePointer<DeviceModPanel> safe (this);
    std::vector<MenuItem> items;
    items.push_back ({ "TURN IT THE OTHER WAY (POLARITY)", [safe, k] { if (safe) safe->invertRoute (k); } });
    for (float a : { 1.0f, 0.5f, 0.25f, -0.25f, -0.5f, -1.0f })
        items.push_back ({ "AMOUNT " + amountText (a), [safe, k, a] { if (safe) safe->setRouteAmount (k, a, false); } });
    items.push_back ({ "REMOVE THIS TARGET", [safe, k] { if (safe) safe->removeRoute (k); } });
    showMenu (paramName (r.param) + " (MOD " + juce::String (m + 1) + ")", std::move (items));
}

void DeviceModPanel::addKnob (const juce::String& name, float value, std::function<juce::String (float)> fmt, std::function<void (float, bool)> set, bool bipolar, float def, int route)
{
    if (nKnobs >= kKnobs) return;
    auto& k = knobs[nKnobs++];
    k.s->setName (name);
    k.s->setLabel (name);
    k.s->format = std::move (fmt);
    k.s->bipolar = bipolar;
    k.s->defaultValue = def;
    k.s->setValue (value);
    k.s->dialPx = dialUnits;   // (D1: resized() sets the size the room allows)
    k.set = std::move (set);
    k.route = route;
    k.modParam = -1;
}

// (Production Workflow D8) which of the modulator's controls each knob shows: its continuous knobs by name, a route's AMOUNT by its route
int DeviceModPanel::knobModParam (const juce::String& name) const
{
    for (int i = 0; i < nKnobs; ++i) if (knobs[i].s->getName() == name) return knobs[i].modParam;
    return -1;
}

bool DeviceModPanel::knobLinked (const juce::String& name) const
{
    const int m = const_cast<DeviceModPanel*> (this)->modulator(), p = knobModParam (name);
    if (m < 0 || p < 0) return false;
    for (const auto& md : proc.song.mixer.mods.mod)
        if (md.on()) for (const auto& r : md.route) if (r.valid() && r.target == kModModBase + m && r.param == p) return true;
    return false;
}

bool DeviceModPanel::linkFrom (int from, int param)
{
    const int m = modulator();
    auto& mods = proc.song.mixer.mods;
    if (m < 0 || from < 0 || from >= kMods || ! mods.mod[from].on() || mods.linkWouldCycle (from, m) || ! modLinkable (mods.mod[m].source, param)) return false;
    int free = -1;
    for (int k = 0; k < kModRoutes && free < 0; ++k) if (! mods.mod[from].route[k].valid()) free = k;
    if (free < 0) { say ("MOD " + juce::String (from + 1) + " HAS NO ROUTE FREE (8 IN USE)"); return false; }
    const auto name = "MOD " + juce::String (m + 1) + ": " + juce::String (modLinkParamName (mods, m, param));
    edit ("MOD " + juce::String (from + 1) + " MOVES " + name, false, [from, free, m, param, name] (ModSettings& s)
    {
        ModRoute r; r.target = kModModBase + m; r.param = param; r.amount = 0.5f; r.base = 0.5f; r.name = name.toStdString();
        s.mod[from].route[free] = r;
    });
    say ("MOD " + juce::String (from + 1) + " NOW MOVES " + name + " (AMOUNT ON THE MODULATION PAGE)");
    return true;
}

bool DeviceModPanel::unlinkFrom (int from, int param)
{
    const int m = modulator();
    if (m < 0 || from < 0 || from >= kMods) return false;
    int at = -1;
    for (int k = 0; k < kModRoutes; ++k) { const auto& r = proc.song.mixer.mods.mod[from].route[k]; if (r.valid() && r.target == kModModBase + m && r.param == param) at = k; }
    if (at < 0) return false;
    edit ("MOD " + juce::String (from + 1) + " NO LONGER MOVES MOD " + juce::String (m + 1), false, [from, at] (ModSettings& s) { s.mod[from].route[at] = ModRoute {}; });
    return true;
}

juce::StringArray DeviceModPanel::knobMenuItems (const juce::String& name)
{
    juce::StringArray out;
    for (int i = 0; i < nKnobs; ++i)
        if (knobs[i].s->getName() == name)
        {
            lastMenu.clear();
            showKnobMenu (i);
            for (const auto& it : lastMenu) out.add (it);
        }
    return out;
}

void DeviceModPanel::showKnobMenu (int i)
{
    const int m = modulator();
    if (m < 0 || i < 0 || i >= nKnobs) return;
    const int param = knobs[i].modParam, route = knobs[i].route;
    juce::Component::SafePointer<DeviceModPanel> safe (this);
    std::vector<MenuItem> items;
    if (route >= 0)
    {
        const auto& r = proc.song.mixer.mods.mod[m].route[route];
        if (r.valid())
        {
            items.push_back ({ "TURN IT THE OTHER WAY (POLARITY)", [safe, route] { if (safe) safe->invertRoute (route); } });
            for (float a : { 1.0f, 0.5f, 0.25f, -0.25f, -0.5f, -1.0f })
                items.push_back ({ "AMOUNT " + amountText (a), [safe, route, a] { if (safe) safe->setRouteAmount (route, a, false); } });
            items.push_back ({ "REMOVE THIS TARGET", [safe, route] { if (safe) safe->removeRoute (route); } });
        }
    }
    if (param >= 0)
    {
        // (D8) another modulator moves this control - only one it doesn't move itself (no circles); one already moving it can stop
        const auto& mods = proc.song.mixer.mods;
        for (int f = 0; f < kMods; ++f)
        {
            if (f == m || ! mods.mod[f].on()) continue;
            bool already = false;
            for (const auto& r : mods.mod[f].route) already = already || (r.valid() && r.target == kModModBase + m && r.param == param);
            if (already) items.push_back ({ "MOD " + juce::String (f + 1) + " STOPS MOVING IT", [safe, f, param] { if (safe) safe->unlinkFrom (f, param); } });
            else if (! mods.linkWouldCycle (f, m)) items.push_back ({ "MOD " + juce::String (f + 1) + " (" + juce::String (modSourceName (mods.mod[f].source)) + ") MOVES IT", [safe, f, param] { if (safe) safe->linkFrom (f, param); } });
        }
    }
    if (items.empty()) items.push_back ({ "NO OTHER MODULATOR CAN MOVE IT (ONLY ONES IT DOESN'T MOVE)", [] {} });
    for (const auto& it : items) lastMenu.push_back (it.name);
    const auto title = knobs[i].s->getName() + " (MOD " + juce::String (m + 1) + ")";
    if (menuQuiet) return;
    showMenu (title, std::move (items));
}

void DeviceModPanel::addKey (const juce::String& name, bool on, std::function<void()> click)
{
    if (nKeys >= kKeys) return;
    auto& k = keys[nKeys++];
    k.b->setButtonText (name);
    k.b->setToggleState (on, juce::dontSendNotification);
    k.click = std::move (click);
}

// (item 32) WHOSE NOTES TRIGGER IT? - AUTO (an instrument's insert: that instrument's notes, any track, the keys), ANY TRACK, TRACK 1-16
std::vector<MenuItem> DeviceModPanel::notesMenuItems()
{
    juce::Component::SafePointer<DeviceModPanel> safe (this);
    auto hex = [] (int i) { return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2); };
    std::vector<MenuItem> items;
    const auto place = slotPlace (fxSlot);
    if (place.owner == SlotOwner::Instrument)
    {
        const int ins = place.index;
        items.push_back ({ "AUTO: INSTRUMENT " + hex (ins) + "'S NOTES - ON ANY TRACK IT PLAYS ON, AND FROM THE KEYS", [safe, ins, hex]
        {
            if (! safe) return;
            const int mm = safe->modulator();
            if (mm < 0) return;
            safe->editMod ("NOTES: AUTO " + hex (ins), false, [ins] (Modulator& mdd) { mdd.x.notesInstr = ins; });
            safe->say ("AUTO: INSTRUMENT " + hex (ins) + "'S NOTES TRIGGER IT - ON EVERY TRACK IT PLAYS ON, AND THE KEYS WHILE YOU PLAY IT");
        } });
    }
    for (int t = -1; t < kMixTracks; ++t)
        items.push_back ({ t < 0 ? juce::String ("NOTES FROM ANY TRACK") : "NOTES FROM TRACK " + juce::String (t + 1), [safe, t]
        {
            if (! safe) return;
            const int mm = safe->modulator();
            if (mm < 0) return;
            const auto& ps = modParams (safe->proc.song.mixer.mods.mod[mm].source);
            if (safe->proc.song.mixer.mods.mod[mm].x.notesInstr >= 0)   // (AUTO off and NOTES FROM set: one step)
            {
                int pi = -1; for (int i = 0; i < (int) ps.size(); ++i) if (ps[(size_t) i].name == "NOTES FROM") pi = i;
                const float v = notesFromValue (t);
                safe->editMod (t < 0 ? juce::String ("NOTES FROM ANY TRACK") : "NOTES FROM TRACK " + juce::String (t + 1), false,
                               [pi, v] (Modulator& mdd) { mdd.x.notesInstr = -1; if (pi >= 0 && pi < kModParams) mdd.p[pi] = v; });
                return;
            }
            for (int i = 0; i < (int) ps.size(); ++i) if (ps[(size_t) i].name == "NOTES FROM") safe->setParam (i, notesFromValue (t), false);
        } });
    return items;
}

void DeviceModPanel::configureControls (const Modulator& md, int m)
{
    nKnobs = nKeys = 0;
    const float* p = md.p;
    const auto src = md.source;
    auto param = [this] (int i) { return [this, i] (float v, bool merge) { setParam (i, v, merge); }; };
    auto text = [src, &md] (int i) { return [src, i, pp = std::vector<float> (md.p, md.p + kModParams)] (float v) mutable { pp[(size_t) i] = v; return juce::String (modParamText (src, i, pp.data())); }; };
    auto notesKey = [this, &md]
    {
        const int from = modNotesFrom (md);
        auto hex = [] (int i) { return juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2); };
        // (item 32) AUTO: an instrument's notes, wherever it plays and from the keys
        const int ai = md.x.notesInstr;
        addKey (ai >= 0 ? "AUTO: " + hex (ai) : from < 0 ? juce::String ("ANY TRACK") : "TRACK " + juce::String (from + 1), ai >= 0, [this]
        {
            showMenu ("WHOSE NOTES TRIGGER IT?", notesMenuItems());
        });
    };
    switch (src)
    {
        case ModSource::Lfo:
        {
            const bool sync = p[2] > 0.5f;
            addKnob ("SHAPE", p[0], text (0), param (0), false, 0.0f);
            addKnob ("RATE", p[1], text (1), param (1), false, 6.0f / 11.0f);
            addKnob ("PHASE", p[4], text (4), param (4), false, 0.0f);
            addKnob ("OFFSET", 0.5f * (md.x.offset + 1.0f), [] (float v) { return amountText (v * 2.0f - 1.0f); },
                     [this] (float v, bool merge) { setExt ("OFFSET", [v] (ModExt& x) { x.offset = juce::jlimit (-1.0f, 1.0f, v * 2.0f - 1.0f); }, merge); }, true, 0.5f);
            addKnob ("DELAY", md.x.delay, [sync] (float v) { return juce::String (modLfoTimeText (v, sync)); },
                     [this] (float v, bool merge) { setExt ("DELAY", [v] (ModExt& x) { x.delay = v; }, merge); }, false, 0.0f);
            addKnob ("FADE", md.x.fade, [sync] (float v) { return juce::String (modLfoTimeText (v, sync)); },
                     [this] (float v, bool merge) { setExt ("FADE", [v] (ModExt& x) { x.fade = v; }, merge); }, false, 0.0f);
            addKey ("SYNC", sync, [this, sync] { setParam (2, sync ? 0.0f : 1.0f, false); });
            const int trig = md.x.oneShot ? 2 : p[3] > 0.5f ? 1 : 0;
            addKey (trig == 2 ? "ONE-SHOT" : trig == 1 ? "RETRIG" : "FREE", trig > 0, [this, trig] { setTrigger ((trig + 1) % 3); });
            addKey ("UNIPOLAR", md.x.unipolar, [this, u = md.x.unipolar] { setExt (u ? "BIPOLAR" : "UNIPOLAR", [u] (ModExt& x) { x.unipolar = ! u; }); });
            addKey ("DRAWN", md.x.drawn, [this, d = md.x.drawn] { setExt (d ? "SHAPE WAVE" : "DRAWN WAVE", [d] (ModExt& x) { x.drawn = ! d; if (! d && x.numPts < 2) modDefaultShape (x, ModSource::Lfo); }); });
            notesKey();
            break;
        }
        case ModSource::Env:
            addKnob ("ATTACK", p[0], text (0), param (0), false, 0.1f);
            addKnob ("DECAY", p[1], text (1), param (1), false, 0.5f);
            addKnob ("SUSTAIN", p[2], [] (float v) { return pct (v); }, param (2), false, 0.6f);
            addKnob ("RELEASE", p[3], text (3), param (3), false, 0.45f);
            addKey ("ONE-SHOT", p[5] > 0.5f, [this, on = p[5] > 0.5f] { setParam (5, on ? 0.0f : 1.0f, false); });
            notesKey();
            addKey ("MSEG", false, [this] { setEnvType (true); });
            break;
        case ModSource::Mseg:
        {
            addKnob ("LENGTH", p[0], text (0), param (0), false, 9.0f / 11.0f);
            addKey ("SYNC", p[1] > 0.5f, [this, on = p[1] > 0.5f] { setParam (1, on ? 0.0f : 1.0f, false); });
            addKey ("LOOP", p[2] > 0.5f, [this, on = p[2] > 0.5f] { setParam (2, on ? 0.0f : 1.0f, false); });
            addKey ("RETRIG", p[3] > 0.5f, [this, on = p[3] > 0.5f] { setParam (3, on ? 0.0f : 1.0f, false); });
            notesKey();
            addKey ("ADSR", false, [this] { setEnvType (false); });
            addKey ("RESET", false, [this] { graphView->resetShape(); });
            break;
        }
        case ModSource::Follower:
            addKnob ("TRACK", p[0], text (0), param (0), false, 0.0f);
            addKnob ("ATTACK", p[1], text (1), param (1), false, 0.2f);
            addKnob ("RELEASE", p[2], text (2), param (2), false, 0.4f);
            addKnob ("GAIN", p[3], text (3), param (3), false, 0.5f);
            break;
        case ModSource::Stepper:
        {
            const int count = modStepCount (md);
            addKnob ("RATE", p[0], text (0), param (0), false, 1.0f / 11.0f);
            addKnob ("STEPS", (float) (count - 1) / (float) (kModStepsMax - 1), [] (float v) { return juce::String (1 + juce::roundToInt (v * (kModStepsMax - 1))); },
                     [this] (float v, bool merge)
                     {
                         const int c = 1 + juce::roundToInt (juce::jlimit (0.0f, 1.0f, v) * (kModStepsMax - 1));
                         // up to 16: the STEPS knob as before (saved as before); more: the STEPPER's own count (v41, D2)
                         editMod ("STEPS", merge, [c] (Modulator& md2)
                         {
                             if (c <= kModSteps) { md2.x.stepCount = 0; md2.p[1] = (float) (c - 1) / (float) (kModSteps - 1); }
                             else md2.x.stepCount = c;
                         });
                     }, false, 1.0f);
            addKnob ("GLIDE", p[2], [] (float v) { return pct (v); }, param (2), false, 0.0f);
            addKnob ("SWING", md.x.swing, [] (float v) { return pct (v); }, [this] (float v, bool merge) { setExt ("SWING", [v] (ModExt& x) { x.swing = v; }, merge); }, false, 0.0f);
            const int trig = md.x.oneShot ? 2 : p[3] > 0.5f ? 1 : 0;
            addKey (trig == 2 ? "ONE-SHOT" : trig == 1 ? "RETRIG" : "FREE", trig > 0, [this, trig] { setTrigger ((trig + 1) % 3); });
            notesKey();
            break;
        }
        default:
        {
            // (item 33, MORE) any other source (a RANDOM, a MACRO ...): its own continuous controls, as the MODULATION page has them
            const auto& ps = modParams (src);
            for (int q = 0; q < (int) ps.size() && q < kModParams; ++q)
            {
                if (ps[(size_t) q].toggle || ps[(size_t) q].hidden) continue;
                addKnob (juce::String (ps[(size_t) q].name), md.p[q], [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }, [this, q] (float v, bool merge) { setParam (q, v, merge); }, false, ps[(size_t) q].def);
            }
            break;
        }
    }
    // the controls of this effect it moves: an AMOUNT knob for the first (bipolar: negative turns it down - its polarity);
    // the rest from TARGETS (and all of them on the MODULATION page)
    int mine[kModRoutes];
    const int n = deviceRoutes (md, fxSlot, mine);
    if (n > 0)
    {
        const int k = mine[0];
        addKnob (paramName (md.route[k].param), 0.5f * (md.route[k].amount + 1.0f), [] (float v) { return amountText (v * 2.0f - 1.0f); },
                 [this, k] (float v, bool merge) { setRouteAmount (k, v * 2.0f - 1.0f, merge); }, true, 0.75f, k);
    }
    addKey (n > 1 ? "TARGETS " + juce::String (n) : juce::String ("TARGETS"), false, [this]
    {
        const int mm = modulator();
        if (mm < 0) return;
        juce::Component::SafePointer<DeviceModPanel> safe (this);
        std::vector<MenuItem> items;
        int mr[kModRoutes];
        const int nr = deviceRoutes (proc.song.mixer.mods.mod[mm], fxSlot, mr);
        for (int j = 0; j < nr; ++j)
        {
            const auto& r = proc.song.mixer.mods.mod[mm].route[mr[j]];
            items.push_back ({ paramName (r.param) + " " + amountText (r.amount) + "...", [safe, k = mr[j]] { if (safe) safe->showRouteMenu (k); } });
        }
        items.push_back ({ "MOVE ANOTHER CONTROL...", [safe] { if (safe) safe->showAddMenu(); } });
        const int other = routesElsewhere (proc.song.mixer.mods.mod[mm], fxSlot);
        if (other > 0) items.push_back ({ "IT MOVES " + juce::String (other) + " MORE ELSEWHERE: THE MODULATION PAGE", [safe, mm] { if (safe && safe->onOpenModPage) safe->onOpenModPage (mm); } });
        showMenu ("MOD " + juce::String (mm + 1) + " MOVES", std::move (items));
    });
    // (D8) which control each knob shows - a continuous knob of the modulator's (by name), a route's AMOUNT (by its route): another
    // modulator can move it (right-click), and it shows the M mark when one does
    const auto& ps = modParams (src);
    for (int i = 0; i < nKnobs; ++i)
    {
        if (knobs[i].route >= 0) { knobs[i].modParam = kModParams + knobs[i].route; continue; }
        for (int q = 0; q < (int) ps.size(); ++q)
            if (ps[(size_t) q].name == knobs[i].s->getName().toStdString() && modLinkable (src, q)) knobs[i].modParam = q;
    }
    juce::ignoreUnused (m);
}

void DeviceModPanel::refresh()
{
    shownTabs.clear();
    if (fxSlot >= 0 && fxSlot < kTotalSlots) shownTabs = deviceTabs (proc.song.mixer.slot (fxSlot), fxSlot);
    // (M-5, owner 24 Dec 2026) the V4 default: the song's modulators are reached from the MODULATION page (SONG MODULATORS) and the bank's
    // dock, so none of their tabs here; what stays is the effect's own - a TREMOLO's GATE steps (D7)
    const bool v4Folded = modV4Default() && ! v4Open;   // (opened from SONG MODULATORS: the whole section)
    v4GateOnly = v4Folded && fxSlot >= 0 && fxSlot < kTotalSlots && tremoloGateOn (proc.song.mixer.slot (fxSlot));
    if (v4Folded) { shownTabs.clear(); pinned = -1; }
    if (! shownTabs.empty() && std::find (shownTabs.begin(), shownTabs.end(), curTab) == shownTabs.end()) curTab = shownTabs.front();
    for (int i = 0; i < (int) DeviceTab::Count; ++i)
    {
        const bool shown = std::find (shownTabs.begin(), shownTabs.end(), (DeviceTab) i) != shownTabs.end();
        tabBtn[i]->setVisible (shown);
        tabBtn[i]->setToggleState (shown && (DeviceTab) i == curTab && pinned < 0, juce::dontSendNotification);
    }
    {
        // (item 33) MORE (n): the modulators moving it that no tab shows - lit while one of them is shown here
        const auto others = otherModulators();
        if (pinned >= 0 && std::find (others.begin(), others.end(), pinned) == others.end()) pinned = -1;
        otherBtn.setVisible (! others.empty() && ! shownTabs.empty());
        otherBtn.setButtonText ("MORE " + juce::String ((int) others.size()));
        otherBtn.setToggleState (pinned >= 0, juce::dontSendNotification);
    }
    // (D7) the GATE's steps: a tab of their own while the TREMOLO's GATE is on (chosen when it comes on)
    gateShown = fxSlot >= 0 && fxSlot < kTotalSlots && tremoloGateOn (proc.song.mixer.slot (fxSlot));
    if (gateShown && ! gateWasShown) onGate = true;
    if (v4GateOnly) onGate = true;   // (no other tab to be on)
    if (! gateShown) onGate = false;
    gateWasShown = gateShown;
    gateTabBtn.setVisible (gateShown);
    gateTabBtn.setToggleState (gateShown && onGate, juce::dontSendNotification);
    if (gateShown && onGate) for (auto& b : tabBtn) b->setToggleState (false, juce::dontSendNotification);
    foldBtn.setVisible (anyShown());
    foldBtn.setButtonText (folded ? "+" : "-");
    const int m = modulator();
    const bool body = ! folded && anyShown();
    bypassBtn.setVisible (m >= 0);
    modBtn.setVisible (m >= 0);
    if (m >= 0)
    {
        const auto& md = proc.song.mixer.mods.mod[m];
        bypassBtn.setToggleState (md.x.bypass, juce::dontSendNotification);
        modBtn.setButtonText ("MOD " + juce::String (m + 1));
        if (body) { configureControls (md, m); graphView->show (md, m, (double) proc.song.tempo); }
    }
    else { nKnobs = nKeys = 0; graphView->clear(); }
    graphView->setVisible (body && m >= 0 && graphView->mode() != ModGraph::Mode::None);
    for (int i = 0; i < kKnobs; ++i) knobs[i].s->setVisible (body && m >= 0 && i < nKnobs);
    for (int i = 0; i < kKeys; ++i) keys[i].b->setVisible (body && m >= 0 && i < nKeys);
    // no modulator on the tab yet: ADD (or why not)
    emptyText = {};
    bool canAdd = m < 0 && body;
    if (canAdd)
    {
        const auto& ms = proc.song.mixer.mods;
        if (curTab == DeviceTab::Lfo2 && deviceModulator (ms, fxSlot, DeviceTab::Lfo1) < 0) { emptyText = "ADD LFO 1 FIRST"; canAdd = false; }
        else if (curTab == DeviceTab::Env2 && deviceModulator (ms, fxSlot, DeviceTab::Env1) < 0) { emptyText = "ADD ENV 1 FIRST"; canAdd = false; }
        else if (ms.firstFree() < 0) { emptyText = capacityText(); canAdd = false; }
        else emptyText = juce::String (deviceTabName (curTab)) + ": NONE YET. ADD ONE AND PICK WHAT IT MOVES - IT TAKES A FREE MODULATOR ("
                         + juce::String (kMods - ms.used()) + " OF " + juce::String (kMods) + " FREE)";
        const int others = deviceOthers (ms, fxSlot);
        if (others > 0) emptyText += "  ·  " + juce::String (others) + " MORE MOVE THIS EFFECT: MORE " + juce::String (others) + " SHOWS THEM HERE";
    }
    if (body && gateShown && onGate) { canAdd = false; emptyText = {}; }
    gate->setVisible (body && gateShown && onGate);
    if (gate->isVisible()) gate->show (proc.song.mixer.slot (fxSlot));
    addBtn.setVisible (canAdd);
    addBtn.setButtonText ("ADD " + juce::String (deviceTabName (curTab)) + "...");
    pageBtn.setVisible (body && m < 0 && ! onGateTab() && proc.song.mixer.mods.firstFree() < 0);
    // (item 1) the room it wants changed (a modulator added or removed, another tab): the page lays itself out again
    const int want = heightFor (std::max (1, getWidth())) * 2 + (m >= 0 ? 1 : 0);   // (and whether there is a modulator: the page's tier)
    const bool relayout = want != lastWant && lastWant >= 0 && getParentComponent() != nullptr;
    lastWant = want;
    if (relayout) getParentComponent()->resized();   // (its bounds may stay the same: resized() below lays out the new controls)
    resized();
    repaint();
}

void DeviceModPanel::tick()
{
    if (folded) return;
    if (gate->isVisible())
        gate->tick (proc.player.mixer().uiFxStep[std::clamp (fxSlot, 0, kTotalSlots - 1)].load (std::memory_order_relaxed), proc.player.isPlaying());
    const int m = modulator();
    if (m < 0) return;
    const auto& me = proc.player.mixer().mods;
    graphView->tick (me.uiStep[m].load (std::memory_order_relaxed), me.uiOut[m].load (std::memory_order_relaxed), modulationEngineRuns (proc));
}

juce::StringArray DeviceModPanel::knobNames() const
{
    juce::StringArray out;
    for (int i = 0; i < nKnobs; ++i) if (knobs[i].s->isVisible()) out.add (knobs[i].s->getName());
    return out;
}

juce::StringArray DeviceModPanel::keyNames() const
{
    juce::StringArray out;
    for (int i = 0; i < nKeys; ++i) if (keys[i].b->isVisible()) out.add (keys[i].b->getButtonText());
    return out;
}

PixSlider* DeviceModPanel::knobNamed (const juce::String& n) const
{
    for (int i = 0; i < nKnobs; ++i) if (knobs[i].s->getName() == n) return knobs[i].s.get();
    return nullptr;
}

PixButton* DeviceModPanel::keyNamed (const juce::String& n) const
{
    for (int i = 0; i < nKeys; ++i) if (keys[i].b->getButtonText() == n) return keys[i].b.get();
    return nullptr;
}

void DeviceModPanel::resized()
{
    const float px = Theme::px;
    const int rowH = (int) (px * 11), gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars, float scale) { return (int) (px * 5.2f * chars * scale + px * 4); };
    auto r = getLocalBounds().reduced ((int) (px * 3), (int) (px * 2));   // (inside the module's border)
    // the header: the tabs, then BYPASS, the modulator and the fold key on the right
    auto head = r.removeFromTop (rowH);
    foldBtn.setBounds (head.removeFromRight (charsW (1, 1.0f))); head.removeFromRight (gap);
    if (modBtn.isVisible()) { modBtn.setBounds (head.removeFromRight (charsW (6, 0.8f))); head.removeFromRight (gap); }
    if (bypassBtn.isVisible()) { bypassBtn.setBounds (head.removeFromRight (charsW (6, 0.8f))); head.removeFromRight (gap * 2); }
    if (gateShown) { gateTabBtn.setBounds (head.removeFromLeft (std::min (head.getWidth(), charsW (10, 0.8f)))); head.removeFromLeft (gap * 2); }
    for (auto t : shownTabs)
    {
        auto& b = *tabBtn[(int) t];
        b.setBounds (head.removeFromLeft (std::min (head.getWidth(), charsW (b.getButtonText().length(), 0.8f)))); head.removeFromLeft (gap);
    }
    if (otherBtn.isVisible()) otherBtn.setBounds (head.removeFromLeft (std::min (head.getWidth(), charsW (otherBtn.getButtonText().length(), 0.8f))));   // (item 33)
    infoArea = {}; emptyArea = {}; gateInfo = {}; noRoom = false; compact = false; cramped = false;
    moreBtn.setVisible (false);
    if (folded || ! anyShown()) return;
    r.removeFromTop ((int) (px * 3));
    // (D1, item 1) the body has all the height the page gave the section (at least bodyUnits(), the page's minimum)
    auto body = r;
    graphOnTop = false;
    if (onGateTab())
    {
        // the GATE's steps across the body (taller with the room, 26 to 60 units), the hint under them
        const int gateH = juce::jlimit ((int) (px * 26), std::max ((int) (px * 26), (int) (px * 60)), body.getHeight() - rowH - gap * 2);
        cramped = body.getHeight() < (int) (px * 26) + gap * 2 + rowH;
        gate->setBounds (body.removeFromTop (gateH));
        body.removeFromTop (gap * 2);
        gateInfo = body.removeFromTop (rowH).toFloat();
        return;
    }
    if (modulator() < 0) cramped = body.getHeight() < rowH;
    if (modulator() < 0)
    {
        auto row = body.removeFromTop (rowH);
        addBtn.setBounds (row.removeFromLeft (charsW (12, 0.8f)));
        pageBtn.setBounds (addBtn.isVisible() ? juce::Rectangle<int>() : body.removeFromTop (rowH).withWidth (charsW (16, 0.8f)));
        if (! addBtn.isVisible()) row = row.withX (body.getX()).withWidth (body.getWidth());
        emptyArea = (addBtn.isVisible() ? row.withTrimmedLeft (gap * 2) : row).toFloat();
        if (! addBtn.isVisible() && pageBtn.isVisible()) emptyArea = juce::Rectangle<int> (body.getX(), getLocalBounds().getY() + rowH + (int) (px * 3), body.getWidth(), rowH).toFloat();
        return;
    }
    // the controls in the effect grid's cells; keys two to a cell. (D1, item 1) Their dial adapts to the room, between kModDialMin
    // and kModDialMax - the largest that keeps the graph: over the knobs (concept A; one row, else two) with a graph of at least
    // kGraphTopMinH, else at the knobs' left (two rows as before, else one, else three) at least kGraphMinW wide. No room for a graph
    // at any size: the knobs alone. No room for them either: none of them shown half cut off - a line says where they are.
    const auto lay = plan (body.getWidth(), body.getHeight());
    const auto arr = lay.arr;
    const int cw = lay.cw, ch = lay.ch, cols = lay.cols, rows = lay.rows;
    const bool hasGraph = graphView->mode() != ModGraph::Mode::None;
    dialUnits = lay.dial;
    auto spanW = [gap] (int n, int w) { return n * w + (n - 1) * gap; };
    graphOnTop = arr == Arr::Top;
    noRoom = arr == Arr::NoRoom;
    compact = arr == Arr::Row;
    graphView->setVisible (hasGraph && (arr == Arr::Top || arr == Arr::Side || arr == Arr::Row));
    // (Row: the route's AMOUNT knobs first, then the modulator's own, as many as fit; no keys - MORE... has them all)
    int order[kKnobs], no = 0;
    for (int i = 0; i < nKnobs; ++i) if (knobs[i].route >= 0) order[no++] = i;
    for (int i = 0; i < nKnobs; ++i) if (knobs[i].route < 0) order[no++] = i;
    const int shownKnobs = compact ? cols : nKnobs;
    for (int i = 0; i < kKnobs; ++i) knobs[i].s->setVisible (false);
    for (int k = 0; k < (noRoom ? 0 : shownKnobs); ++k) knobs[order[k]].s->setVisible (true);
    for (int i = 0; i < kKeys; ++i) keys[i].b->setVisible (! noRoom && ! compact && i < nKeys);
    moreBtn.setVisible (compact);
    if (noRoom)
    {
        // (the header stays: MOD n opens the MODULATION page, where every control of it is; with a line's room, MORE... too)
        if (body.getHeight() >= rowH)
        {
            auto line = body.removeFromTop (rowH);
            const int moreW = (int) (px * 5.2f * 7 * 0.8f + px * 4);
            moreBtn.setBounds (line.removeFromRight (moreW));
            moreBtn.setVisible (true);
            line.removeFromRight (gap * 2);
            emptyArea = line.toFloat();
        }
        return;
    }
    for (int i = 0; i < nKnobs; ++i) if (knobs[i].s->dialPx != dialUnits) { knobs[i].s->dialPx = dialUnits; knobs[i].s->repaint(); }
    if (compact)
    {
        // one row: the graph at the left (the room the knobs and MORE... leave), the knobs, MORE... at the right
        const int moreW = (int) (px * 5.2f * 7 * 0.8f + px * 4);
        const int knobsW = spanW (cols, cw);
        auto row = body.withHeight (ch);
        if (graphView->isVisible())
        {
            graphView->setBounds (row.removeFromLeft (std::max ((int) (px * kGraphRowW), row.getWidth() - knobsW - moreW - gap * 5)));
            row.removeFromLeft (gap * 3);
        }
        for (int k = 0; k < cols; ++k) { knobs[order[k]].s->setBounds (row.removeFromLeft (cw)); row.removeFromLeft (gap); }
        row.removeFromLeft (gap);
        moreBtn.setBounds (row.removeFromLeft (moreW).withSizeKeepingCentre (moreW, rowH));
        return;
    }
    const int stripH = lay.strip ? rowH + gap : 0;
    const int gridW = std::max (spanW (cols, cw), lay.strip ? lay.stripW : 0), gridH = spanW (rows, ch) + stripH;
    if (arr == Arr::Top)
    {
        // concept A: the graph across the top (at most kGraphMaxH), the knobs centred under it
        const int graphH = std::min ((int) (px * kGraphMaxH), body.getHeight() - gridH - gap * 3);
        graphView->setBounds (body.removeFromTop (graphH));
        body.removeFromTop (gap * 3);
        body = body.withTrimmedLeft (std::max (0, (body.getWidth() - gridW) / 2)).withWidth (std::min (body.getWidth(), gridW));
    }
    else if (arr == Arr::Side)
    {
        // the graph at the left, the body's height (at least the knobs' rows, at most kGraphMaxH beyond them)
        const int graphW = body.getWidth() - gridW - gap * 3;
        const int graphH = std::min (body.getHeight(), std::max (gridH, (int) (px * kGraphMaxH)));
        graphView->setBounds (body.removeFromLeft (graphW).withHeight (graphH));
        body.removeFromLeft (gap * 3);
    }
    else
    {
        // the knobs alone: with a graph to show, the section isn't whole (item 1, CP2 review: every graph reachable) - EXPAND at the
        // right where it fits, and a click on a tab expands too
        if (hasGraph)
        {
            cramped = true;
            const int moreW = (int) (px * 5.2f * 7 * 0.8f + px * 4);
            if (body.getWidth() - gridW >= moreW + gap * 4)
            {
                moreBtn.setBounds (body.removeFromRight (moreW).withHeight (rowH));
                moreBtn.setVisible (true);
                body.removeFromRight (gap * 2);
            }
        }
        body = body.withTrimmedLeft (std::max (0, (body.getWidth() - gridW) / 2)).withWidth (std::min (body.getWidth(), gridW));
    }
    int c = 0, k = 0;
    auto cellAt = [&] (int idx) { return juce::Rectangle<int> (body.getX() + (idx % cols) * (cw + gap), body.getY() + (idx / cols) * (ch + gap), cw, ch); };
    juce::ignoreUnused (k);
    for (int i = 0; i < nKnobs; ++i) knobs[i].s->setBounds (cellAt (c++));
    if (lay.strip)
    {
        // the keys in one strip under the knobs, each as wide as its name
        auto row = juce::Rectangle<int> (body.getX(), body.getY() + spanW (rows, ch) + gap, gridW, rowH);
        for (int i = 0; i < nKeys; ++i)
        {
            keys[i].b->setBounds (row.removeFromLeft ((int) (px * 5.2f * (float) keys[i].b->getButtonText().length() * 0.8f + px * 4)));
            row.removeFromLeft (gap);
        }
        return;
    }
    for (int i = 0; i < nKeys; i += 2)
    {
        const auto cell = cellAt (c++);
        const int kh = (cell.getHeight() - gap) / 2;
        keys[i].b->setBounds (cell.withHeight (kh).reduced (0, (int) px));
        if (i + 1 < nKeys) keys[i + 1].b->setBounds (cell.withTrimmedTop (kh + gap).reduced (0, (int) px));
    }
}

void DeviceModPanel::paintOverChildren (juce::Graphics& g)
{
    // each tab holding a modulator: its LED lit (over the key)
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    if (fxSlot < 0) return;
    for (auto t : shownTabs)
    {
        const auto& b = *tabBtn[(int) t];
        if (! b.isVisible() || deviceModulator (proc.song.mixer.mods, fxSlot, t) < 0) continue;
        M::paint::led (g, { (float) b.getRight() - px * 3.0f, (float) b.getY() + px * 3.0f }, px * 2.4f, T, true, T.mod, 0.9f);
    }
    // (D8) a knob another modulator moves: its M mark (as an insert's), top right
    for (int i = 0; i < nKnobs; ++i)
    {
        const auto& s = *knobs[i].s;
        if (! s.isVisible() || knobs[i].modParam < 0 || ! knobLinked (s.getName())) continue;
        const auto r = s.getBounds().toFloat();
        paintKeyBadge (g, r.withSizeKeepingCentre (r.getWidth(), r.getHeight()), "M", T.accent);
    }
}

void DeviceModPanel::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    // the section: a recessed band under the effect's knobs; each tab holding a modulator has its LED lit
    // (owner, 13 Dec 2026: the effects' design) the FX device's module: recessed, its border in POLAR's modulation colour
    auto all = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (all, px * 2.0f);
    {
        juce::Path edge; edge.addRoundedRectangle (all, px * 2.0f);
        M::paint::glowStroke (g, edge, T.mod, T.s (1), T.s (4), 0.10f);
        g.setColour (T.mod.withAlpha (0.38f));
        g.strokePath (edge, juce::PathStrokeType (std::max (1.0f, T.s (1.1f))));
    }
    if (! gateInfo.isEmpty())
        M::paint::textFit (g, "CLICK: OPEN / SHUT   DRAG: PAINT   RIGHT-CLICK: COPY, PASTE, RESET, INVERT, SHIFT",
                           gateInfo, T, true, T.muted, juce::Justification::centredLeft, px * 6.0f);
    if (! emptyArea.isEmpty() && noRoom)
        M::paint::textFit (g, "NO ROOM HERE FOR ITS CONTROLS: EXPAND SHOWS THEM ALL ON THE WHOLE FX PAGE",
                           emptyArea, T, true, T.muted, juce::Justification::centredLeft, px * 5.5f);
    else if (! emptyArea.isEmpty() && emptyText.isNotEmpty())
        M::paint::textFit (g, emptyText, emptyArea, T, true, T.muted, juce::Justification::centredLeft, px * 5.5f);
}
} // namespace prv::ui
