// Paula's Revenge - the MODULATION page (see ModPage.h)
#include "ModPage.h"
#include "../engine/MixRouting.h"
#include "../engine/FxIdentity.h"
#include "MixerPage.h"
#include "ChoiceBox.h"
#include "../engine/Modulation.h"
#include "modern/ModernTheme.h"
#include "ModOverview.h"   // (MOD-V4 B)
#include "BankEdit.h"      // (M-5: MIXER MODULATION's hook)

namespace prv::ui
{
struct ModPage::Row
{
    PixButton name { "-" };
    MiniBar amount { "AMOUNT" };
    PixButton remove { "X" };
    // (Test Build 6, owner 13 Dec 2026: the MODULATION page in the FX device's design, no sliders) POLAR: the AMOUNT as the
    // effects' bipolar 12-unit knob, the control's name on it and its owner on the key above; X is on the key's menu
    PixSlider knob { "AMOUNT" };
};

namespace
{
    juce::String amountText (float a) { const int v = juce::roundToInt (a * 100); return (v > 0 ? "+" : "") + juce::String (v) + "%"; }
}

ModPage::ModPage (PaulaProcessor& p, MixerPage& m) : proc (p), mixer (m)
{
    getProperties().set ("prvModern", true);   // (Beta 2: drawn in the MUTATOR / POLAR design system under those skins)
    for (int i = 0; i < kMods; ++i)
    {
        modBtn[i] = std::make_unique<PixButton> ("", true);
        modBtn[i]->setClickingTogglesState (false);
        modBtn[i]->onClick = [this, i] { select (i); };
        addChildComponent (*modBtn[i]);
    }
    // (D8) the list's banks: each shows how many of its modulators are in use, so none is out of sight unnoticed
    for (int b = 0; b < kModBanks; ++b)
    {
        bankBtn[b] = std::make_unique<PixButton> ("", true);
        bankBtn[b]->setClickingTogglesState (false);
        bankBtn[b]->onClick = [this, b] { if (shownBank() != b) select (b * kModsShown); };
        if (kModBanks > 1) addAndMakeVisible (*bankBtn[b]);
    }
    sourceBtn.onClick = [this] { showSourceMenu(); };
    clearBtn.onClick = [this]
    {
        edit ("MOD " + juce::String (sel + 1) + " CLEARED", false, [] (Modulator& md) { md = Modulator {}; });
        if (onStatus) onStatus ("MOD " + juce::String (sel + 1) + " CLEARED");
    };
    addBtn.onClick = [this] { showTargetMenu(); };
    bypassBtn.setClickingTogglesState (false);
    bypassBtn.onClick = [this] { setBypass (! cur().x.bypass); };
    addAndMakeVisible (bypassBtn);
    smoothBtn.setClickingTogglesState (false);
    smoothBtn.onClick = [this] { setFxSmooth (! proc.song.mixer.fxSmooth); };
    addAndMakeVisible (smoothBtn);
    overview = std::make_unique<ModOverview> (proc);
    addChildComponent (*overview);
    overviewBtn.setClickingTogglesState (false);
    overviewBtn.onClick = [this] { showOverview (! overviewShown()); };
    addAndMakeVisible (overviewBtn);
    mixerModBtn.setClickingTogglesState (false);
    mixerModBtn.onClick = [] { if (openBankHook()) openBankHook() (-1); };   // (PW.6: the channel its dock last showed)
    mixerModBtn.setTooltip ("MIXER MODULATION: EVERY CHANNEL'S OWN LFO 1-8 / DRAW 1-4 / ENV 1-8 (TRACKS, GROUPS, RETURNS, THE MASTER) UNDER THE STRIPS");
    addAndMakeVisible (mixerModBtn);
    allSettingsBtn.setClickingTogglesState (false);
    allSettingsBtn.onClick = [this] { mixer.openSongModulatorSection (sel); };
    allSettingsBtn.setTooltip ("ALL ITS SETTINGS: THE EFFECT IT MOVES, OPENED WITH ITS FULL SECTION - PHASE, OFFSET, DELAY, FADE, SYNC, THE TRIGGER, UNIPOLAR, DRAWN WAVES, MSEG, WHOSE NOTES, LINKS");
    addChildComponent (allSettingsBtn);
    macroA.onClick = [this] { setMacroKnob (0); };
    macroB.onClick = [this] { setMacroKnob (1); };
    for (auto* c : std::initializer_list<juce::Component*> { &sourceBtn, &clearBtn, &addBtn, &macroA, &macroB, &macroTrack }) addAndMakeVisible (c);
    for (int i = 0; i < kModParams; ++i)
    {
        param[i] = std::make_unique<PixSlider> ("");
        param[i]->labelChars = 10;
        param[i]->valueChars = 10;
        param[i]->onDragStart = [this, i]
        {
            const auto& ps = modParams (cur().source);
            if (i < (int) ps.size()) proc.history.mixer ("MOD " + juce::String (sel + 1) + " " + juce::String (ps[(size_t) i].name), true);
        };
        param[i]->onChange = [this, i] (float v) { proc.withLock ([&] { cur().p[i] = v; }); refresh(); };
        param[i]->format = [this, i] (float v)
        {
            const auto& md = cur();
            float tmp[kModParams];
            std::copy (md.p, md.p + kModParams, tmp);
            tmp[i] = v;
            return juce::String (modParamText (md.source, i, tmp));
        };
        paramToggle[i] = std::make_unique<PixButton> ("", true);
        paramToggle[i]->onClick = [this, i]
        {
            const bool on = paramToggle[i]->getToggleState();
            const auto& ps = modParams (cur().source);
            if (i >= (int) ps.size()) return;
            edit ("MOD " + juce::String (sel + 1) + " " + juce::String (ps[(size_t) i].name) + (on ? " ON" : " OFF"), false, [i, on] (Modulator& md) { md.p[i] = on ? 1.0f : 0.0f; });
        };
        addChildComponent (*param[i]);
        addChildComponent (*paramToggle[i]);
    }
    for (int k = 0; k < kModRoutes; ++k)
    {
        rows[k] = std::make_unique<Row>();
        auto& r = *rows[k];
        r.amount.bipolar = true;
        r.amount.format = [] (float v) { return amountText (v * 2.0f - 1.0f); };
        r.amount.onDragStart = [this, k] { proc.history.mixer ("MOD " + juce::String (sel + 1) + " AMOUNT " + juce::String (k + 1), true); };
        r.amount.onChange = [this, k] (float v) { proc.withLock ([&] { cur().route[k].amount = juce::jlimit (-1.0f, 1.0f, v * 2.0f - 1.0f); }); };
        r.amount.onDoubleClick = [this, k] { edit ("MOD " + juce::String (sel + 1) + " AMOUNT " + juce::String (k + 1), false, [k] (Modulator& md) { md.route[k].amount = 0.5f; }); };
        r.knob.rotary = true; r.knob.knob = true; r.knob.bipolar = true;
        r.knob.format = r.amount.format;
        r.knob.onDragStart = r.amount.onDragStart;
        r.knob.onChange = r.amount.onChange;
        r.knob.onDoubleClick = r.amount.onDoubleClick;
        r.knob.onRightClick = [this, k] { if (rows[k]->name.onClick) rows[k]->name.onClick(); };
        r.remove.onClick = [this, k] { removeRoute (k); };
        r.name.onClick = [this, k]
        {
            const auto& rt = cur().route[k];
            if (! rt.valid()) return;
            juce::Component::SafePointer<ModPage> safe (this);
            std::vector<MenuItem> items;
            items.push_back ({ "TURN IT THE OTHER WAY", [safe, k] { if (safe) safe->edit ("MOD AMOUNT", false, [k] (Modulator& md) { md.route[k].amount = -md.route[k].amount; }); } });
            if (rt.target < kTotalSlots)
                items.push_back ({ "GO TO THE EFFECT", [safe, t = rt.target] { if (safe) safe->mixer.openEffect (t); } });
            items.push_back ({ "REMOVE THIS TARGET", [safe, k] { if (safe) safe->removeRoute (k); } });
            showMenu (juce::String (rt.name), std::move (items));
        };
        addChildComponent (r.name); addChildComponent (r.amount); addChildComponent (r.remove); addChildComponent (r.knob);
    }
    refresh();
}

ModPage::~ModPage() = default;

Modulator& ModPage::cur() { return proc.song.mixer.mods.mod[juce::jlimit (0, kMods - 1, sel)]; }

bool ModPage::polar() const { return modern::appliesTo (*this) && modern::live().polar(); }
bool ModPage::amountIsKnob (int k) const { return k >= 0 && k < kModRoutes && rows[k]->knob.isVisible() && ! rows[k]->amount.isVisible() && rows[k]->knob.rotary; }
bool ModPage::paramIsKnob (int i) const { return i >= 0 && i < kModParams && param[i]->isVisible() && param[i]->rotary && param[i]->dialPx == MixerPage::fxDialUnits; }

void ModPage::edit (const juce::String& label, bool merge, std::function<void (Modulator&)> fn)
{
    const int m = sel;
    {
        // (CP17 review s3) any change to a modulator (a source chosen, a route, a paste) that would let it move a group's send into a circle:
        // tried on a copy first, refused with the reason - the routing never holds a loop, even for a moment
        auto probe = std::make_unique<MixerSettings> (proc.song.mixer);
        fn (probe->mods.mod[m]);
        std::string why;
        if (! mixroute::valid (*probe, &why, proc.song.laneMovedGroupSends() | mixroute::modMovedSends (*probe)))
        { if (onStatus) onStatus ("NOT CHANGED: " + juce::String (why).toUpperCase() + " (A GROUP SEND A MODULATOR CAN MOVE COUNTS AS A ROUTE)"); return; }
    }
    mixer.editMixer (label, merge, [m, fn] (MixerSettings& s) { fn (s.mods.mod[m]); });
    refresh();
}

void ModPage::select (int m)
{
    sel = juce::jlimit (0, kMods - 1, m);
    refresh();
    resized();
}

juce::String ModPage::modButtonText (int m) const
{
    const auto& md = proc.song.mixer.mods.mod[m];
    const juce::String n = juce::String (m + 1).paddedLeft (' ', 2);
    if (! md.on()) return n + " -";
    const int r = md.routes();
    return n + " " + juce::String (modSummary (md)) + (r > 0 ? "  >" + juce::String (r) : juce::String()) + (md.x.bypass ? " (OFF)" : "");
}

juce::String ModPage::bankButtonText (int b) const
{
    const int lo = b * kModsShown, hi = std::min (kMods, lo + kModsShown);
    int on = 0;
    for (int m = lo; m < hi; ++m) on += proc.song.mixer.mods.mod[m].on();
    return juce::String (lo + 1) + "-" + juce::String (hi) + ": " + (on == 0 ? juce::String ("NONE") : juce::String (on) + " ON");
}

juce::String ModPage::capacityText() const
{
    return proc.song.mixer.mods.firstFree() < 0 ? "ALL " + juce::String (kMods) + " IN USE: CLEAR ONE" : juce::String();
}

juce::String ModPage::routeText (int k) const
{
    const auto& rt = proc.song.mixer.mods.mod[sel].route[k];
    return rt.valid() ? juce::String (rt.name) : juce::String();
}

juce::String ModPage::targetName (PaulaProcessor& proc, int target, int param)
{
    if (target >= kModStripBase && target < kModStripBase + kMixTracks)
        return "TRACK " + juce::String (target - kModStripBase + 1) + ": " + (param == 0 ? "VOLUME" : param == 1 ? "SEND A" : param == kModStripPan ? "PAN" : "SEND B");
    if (isGroupStripTarget (target))   // (CP16 review s7) a group's strip
    {
        const int g = target - kModGroupStripBase;
        const auto& nm = proc.song.mixer.group[(size_t) g].name;
        return (nm.empty() ? "GROUP " + juce::String (g + 1) : juce::String (nm).toUpperCase() + " (G" + juce::String (g + 1) + ")") + ": "
             + (param == 0 ? "VOLUME" : param == 1 ? "SEND A" : param == 2 ? "SEND B" : "BALANCE");
    }
    if (isModModTarget (target))   // (D8) another modulator's control
        return "MOD " + juce::String (target - kModModBase + 1) + ": " + juce::String (modLinkParamName (proc.song.mixer.mods, target - kModModBase, param));
    if (target < 0 || target >= kTotalSlots) return "-";
    const auto& s = proc.song.mixer.slot (target);
    if (s.type == FxType::Plugin)
    {
        auto* pe = proc.pluginAt (target);
        return juce::String (s.pluginName).toUpperCase() + ": " + (pe ? prv::PluginHost::parameterName (pe->instance(), param).toUpperCase() : "#" + juce::String (param));
    }
    const auto& ps = fxParams (s.type);
    return MixerPage::slotOwner (target) + " " + juce::String (fxName (s.type)) + ": " + (param < (int) ps.size() ? juce::String (ps[(size_t) param].name) : juce::String (param));
}

void ModPage::setSource (ModSource src)
{
    const int m = sel;
    edit ("MOD " + juce::String (m + 1) + " " + juce::String (modSourceName (src)), false, [src] (Modulator& md)
    {
        initModulator (md, src);
        if (src == ModSource::Off) for (auto& r : md.route) r = ModRoute {};
    });
    resized();
    if (onStatus) onStatus ("MOD " + juce::String (m + 1) + ": " + juce::String (modSourceName (src))
                            + (cur().routes() == 0 && src != ModSource::Off ? " - NOW ADD A TARGET" : ""));
}

void ModPage::setBypass (bool b)
{
    edit ("MOD " + juce::String (sel + 1) + (b ? " BYPASSED" : " ON AGAIN"), false, [b] (Modulator& md) { md.x.bypass = b; });
    if (onStatus) onStatus ("MOD " + juce::String (sel + 1) + (b ? " BYPASSED: IT MOVES NOTHING UNTIL SWITCHED ON (ITS TARGETS ARE KEPT)" : " ON AGAIN"));
}

void ModPage::setFxSmooth (bool on)
{
    mixer.editMixer (on ? "SMOOTH FX MOVES ON" : "SMOOTH FX MOVES OFF", false, [on] (MixerSettings& m) { m.fxSmooth = on; });
    refresh();
    if (onStatus) onStatus (on ? "SMOOTH FX MOVES: MODULATED AND AUTOMATED FILTER, DELAY AND DRIVE CONTROLS GLIDE INSTEAD OF STEPPING"
                               : "SMOOTH FX MOVES OFF: THE EFFECTS' CONTROLS MOVE AS IN EARLIER VERSIONS");
}

void ModPage::addRoute (ModRoute r)
{
    auto& md = cur();
    int free = -1;
    for (int k = 0; k < kModRoutes; ++k)
    {
        if (md.route[k].valid() && md.route[k].target == r.target && md.route[k].param == r.param
            && (r.target >= kTotalSlots || fxid::ofCurrent (proc.song.mixer, r.target, md.route[k].fxId))) { free = -2; break; }   // (CP8 review B: a removed effect's route isn't this one's)
        if (free == -1 && ! md.route[k].valid()) free = k;
    }
    if (free == -2) { if (onStatus) onStatus ("MOD " + juce::String (sel + 1) + " ALREADY MOVES " + juce::String (r.name)); return; }
    {
        std::string why;   // (CP16 review s7) a group's send it can't move without making a loop
        if (mixroute::movingSendRefused (proc.song.mixer, proc.song.movedGroupSends(), r.target, r.param, &why))
        { if (onStatus) onStatus ("NOT ADDED: " + juce::String (why)); return; }
    }
    if (free < 0) { if (onStatus) onStatus ("MOD " + juce::String (sel + 1) + " HAS 8 TARGETS ALREADY - REMOVE ONE FIRST"); return; }
    // a level from a FOLLOWER turns a track down (ducking); everything else swings by half
    if (r.target >= kModStripBase && md.source == ModSource::Follower && r.param == 0) r.amount = -1.0f;
    const bool wasOff = ! md.on();
    proc.withLock ([&] { r.fxId = fxid::bindNow (proc.song, r.target); });   // (CP8 review B: bound to the effect chosen now)
    edit ("MOD " + juce::String (sel + 1) + " > " + juce::String (r.name), false, [free, r, wasOff] (Modulator& m)
    {
        if (wasOff) initModulator (m, ModSource::Lfo);
        m.route[free] = r;
    });
    resized();
    if (onStatus) onStatus ("MOD " + juce::String (sel + 1) + " NOW MOVES " + juce::String (r.name) + (wasOff ? " (AN LFO - PICK ANOTHER SOURCE IF YOU LIKE)" : ""));
}

void ModPage::removeRoute (int k)
{
    if (! cur().route[k].valid()) return;
    const auto name = juce::String (cur().route[k].name);
    const int target = cur().route[k].target, param = cur().route[k].param;
    edit ("MOD " + juce::String (sel + 1) + " REMOVE " + name, false, [k] (Modulator& md)
    {
        for (int j = k; j + 1 < kModRoutes; ++j) md.route[j] = md.route[j + 1];   // (the rest move up)
        md.route[kModRoutes - 1] = ModRoute {};
    });
    resized();
    if (onStatus) onStatus ("MOD " + juce::String (sel + 1) + " NO LONGER MOVES " + name + stillMovedBy (proc.song, target, param));   // (PW.6, MOD-01)
}

void ModPage::setStep (int step, float v, bool merge)
{
    if (step < 0 || step >= kModSteps) return;
    if (! merge) proc.history.mixer ("MOD " + juce::String (sel + 1) + " STEPS", false);
    proc.withLock ([&] { cur().steps[step] = juce::jlimit (0.0f, 1.0f, v); });
    repaint (stepsArea.toNearestInt());
}

void ModPage::setMacroKnob (int knob)
{
    const int tr = macroTrack.getValue() - 1, m = sel;
    const AutoTarget t { kModMacroBase + m, 0, ("MOD " + juce::String (m + 1) + " MACRO").toStdString() };
    mixer.editMixer ("TRACK " + juce::String (tr + 1) + (knob == 0 ? " AUTO A = " : " AUTO B = ") + "MOD " + juce::String (m + 1) + " MACRO", false,
                     [tr, knob, t] (MixerSettings& s) { s.trackAuto[tr][knob] = t; });
    if (onStatus) onStatus ("TRACK " + juce::String (tr + 1) + (knob == 0 ? " VXX" : " JXX") + " NOW TURNS MOD " + juce::String (m + 1) + " (00 = ITS LOWEST, FF = ITS HIGHEST)");
    repaint();
}

void ModPage::showSourceMenu()
{
    juce::Component::SafePointer<ModPage> safe (this);
    static const std::pair<ModSource, const char*> list[] = {
        { ModSource::Lfo, "LFO - A WAVE, FREE OR IN TIME WITH THE SONG" },
        { ModSource::Follower, "FOLLOWER - A TRACK'S LEVEL (DUCKING, SIDECHAIN)" },
        { ModSource::Stepper, "STEPPER - 16 STEPS YOU DRAW, IN TIME" },
        { ModSource::Random, "RANDOM - NEW VALUES, STEPPED OR SMOOTH" },
        { ModSource::Key, "KEY - HOW HIGH THE NOTES ARE" },
        { ModSource::Velocity, "VELOCITY - HOW LOUD THE NOTES ARE" },
        { ModSource::Macro, "MACRO - ONE KNOB FOR MANY CONTROLS" },
        { ModSource::Env, "ENV - AN ENVELOPE FROM THE NOTES (ADSR)" },   // (Test Build 6)
        { ModSource::Off, "OFF" } };
    std::vector<MenuItem> items;
    for (const auto& [src, text] : list) items.push_back ({ text, [safe, src = src] { if (safe) safe->setSource (src); } });
    showMenu ("MOD " + juce::String (sel + 1) + " SOURCE", std::move (items));
}

void ModPage::showTargetMenu()
{
    juce::Component::SafePointer<ModPage> safe (this);
    auto& pr = proc;
    auto add = [safe, &pr] (int target, int param, float base)
    {
        if (! safe) return;
        ModRoute r; r.target = target; r.param = param; r.base = base; r.amount = 0.5f;
        r.name = targetName (pr, target, param).toStdString();
        safe->addRoute (r);
    };
    std::vector<MenuItem> groups;
    groups.push_back ({ "A TRACK'S VOLUME OR SENDS...", [safe, add, &pr]
    {
        std::vector<MenuItem> tracks;
        for (int t = 0; t < pr.song.numTracks && t < kMixTracks; ++t)
            tracks.push_back ({ "TRACK " + juce::String (t + 1), [add, t]
            {
                std::vector<MenuItem> ps;
                for (int k = 0; k < kModStripParams; ++k)
                    ps.push_back ({ juce::String (k == 0 ? "VOLUME" : k == 1 ? "SEND A" : "SEND B"), [add, t, k] { add (kModStripBase + t, k, 0.5f); } });
                showMenu ("TRACK " + juce::String (t + 1), std::move (ps));
            } });
        showMenu ("WHICH TRACK?", std::move (tracks));
    } });
    groups.push_back ({ "A GROUP'S VOLUME, SENDS OR BALANCE...", [add, &pr]   // (CP16 review s7)
    {
        std::vector<MenuItem> gs;
        for (int g = 0; g < kGroups; ++g)
            gs.push_back ({ targetName (pr, kModGroupStripBase + g, 0).upToFirstOccurrenceOf (":", false, false), [add, g, &pr]
            {
                std::vector<MenuItem> ps;
                const char* names[kModGroupStripParams] = { "VOLUME", "SEND A", "SEND B", "BALANCE" };
                for (int k = 0; k < kModGroupStripParams; ++k) ps.push_back ({ juce::String (names[k]), [add, g, k] { add (kModGroupStripBase + g, k, 0.5f); } });
                showMenu (targetName (pr, kModGroupStripBase + g, 0).upToFirstOccurrenceOf (":", false, false), std::move (ps));
            } });
        showMenu ("WHICH GROUP?", std::move (gs));
    } });
    // every effect in the song
    int listed = 0;
    for (int slot = 0; slot < kTotalSlots && listed < 14; ++slot)
    {
        const auto& s = proc.song.mixer.slot (slot);
        if (s.type == FxType::None) continue;
        if (isTrackSlot (slot) && trackOfSlot (slot) >= proc.song.numTracks) continue;
        ++listed;
        const juce::String owner = MixerPage::slotOwner (slot) + " INSERT " + juce::String (insertOfSlot (slot) + 1) + ": "
                                 + (s.type == FxType::Plugin ? juce::String (s.pluginName).toUpperCase() : juce::String (fxName (s.type)));
        groups.push_back ({ owner + "...", [add, slot, owner, &pr]
        {
            const auto& sl = pr.song.mixer.slot (slot);
            std::vector<MenuItem> ps;
            if (sl.type == FxType::Plugin)
            {
                if (auto* pe = pr.pluginAt (slot))
                {
                    const auto vals = prv::PluginHost::parameterValues (pe->instance());
                    for (int i = 0; i < (int) vals.size() && i < 16; ++i)
                        ps.push_back ({ prv::PluginHost::parameterName (pe->instance(), i).toUpperCase(), [add, slot, i, b = vals[(size_t) i]] { add (slot, i, b); } });
                }
            }
            else
            {
                const auto& info = fxParams (sl.type);
                for (int i = 0; i < (int) info.size(); ++i)
                    if (info[(size_t) i].target())   // (Test Build 6: not the GATE's steps or mode)
                        ps.push_back ({ juce::String (info[(size_t) i].name), [add, slot, i] { add (slot, i, 0.5f); } });
            }
            if (ps.empty()) return;
            showMenu (owner, std::move (ps));
        } });
    }
    showMenu ("WHAT SHOULD MOD " + juce::String (sel + 1) + " MOVE?", std::move (groups));
}

// ---------------------------------------------------------------- refresh / live values
void ModPage::showOverview (bool on)
{
    overview->setVisible (on);
    overviewBtn.setToggleState (on, juce::dontSendNotification);
    if (on) { overview->refresh(); overview->toFront (false); }
    if (onStatus) onStatus (on ? juce::String ("THE BANKS AT A GLANCE - THE LIST ON THE LEFT IS THE SONG MODULATORS (THE 32-MODULATOR POOL)") : juce::String ("THE SONG MODULATORS"));
}

bool ModPage::overviewShown() const { return overview != nullptr && overview->isVisible(); }

void ModPage::refresh()
{
    if (overviewShown()) overview->refresh();
    allSettingsBtn.setVisible (modV4Default() && polar() && mixer.songModulatorEffect (sel) >= 0);   // (M-5: the V4 default folds the TB6 section away)
    const auto& md = cur();
    const int bank = shownBank();
    for (int i = 0; i < kMods; ++i)
    {
        modBtn[i]->setButtonText (modButtonText (i));
        modBtn[i]->setToggleState (i == sel, juce::dontSendNotification);
        modBtn[i]->setVisible (i / kModsShown == bank);
    }
    for (int b = 0; b < kModBanks; ++b)
    {
        bankBtn[b]->setButtonText (bankButtonText (b));
        bankBtn[b]->setToggleState (b == bank, juce::dontSendNotification);
    }
    sourceBtn.setButtonText ("SOURCE: " + juce::String (modSourceName (md.source)));
    clearBtn.setEnabled (md.on() || md.routes() > 0);
    bypassBtn.setEnabled (md.on());
    smoothBtn.setButtonText (proc.song.mixer.fxSmooth ? "SMOOTH FX MOVES: ON" : "SMOOTH FX MOVES: OFF");
    smoothBtn.setToggleState (proc.song.mixer.fxSmooth, juce::dontSendNotification);
    bypassBtn.setToggleState (md.on() && md.x.bypass, juce::dontSendNotification);
    const auto& ps = modParams (md.source);
    bool layoutChanged = false;
    for (int i = 0; i < kModParams; ++i)
    {
        const bool has = i < (int) ps.size();
        const bool tog = has && ps[(size_t) i].toggle;
        if (param[i]->isVisible() != (has && ! tog) || paramToggle[i]->isVisible() != tog) layoutChanged = true;
        param[i]->setVisible (has && ! tog);
        paramToggle[i]->setVisible (tog);
        if (! has) continue;
        if (tog)
        {
            paramToggle[i]->setButtonText (juce::String (ps[(size_t) i].name) + ": " + (md.p[i] > 0.5f ? "ON" : "OFF"));
            paramToggle[i]->setToggleState (md.p[i] > 0.5f, juce::dontSendNotification);
        }
        else
        {
            param[i]->setLabel (ps[(size_t) i].name);
            param[i]->defaultValue = ps[(size_t) i].def;
            param[i]->setValue (md.p[i]);
            param[i]->repaint();
        }
    }
    const bool macro = md.source == ModSource::Macro;
    if (macroA.isVisible() != macro) layoutChanged = true;
    macroA.setVisible (macro); macroB.setVisible (macro); macroTrack.setVisible (macro);
    for (int k = 0; k < kModRoutes; ++k)
    {
        auto& r = *rows[k];
        const auto& rt = md.route[k];
        const bool v = rt.valid();
        const bool knobs = polar();
        if (r.name.isVisible() != v || r.knob.isVisible() != (v && knobs)) layoutChanged = true;
        r.name.setVisible (v); r.amount.setVisible (v && ! knobs); r.remove.setVisible (v && ! knobs); r.knob.setVisible (v && knobs);
        if (! v) continue;
        r.amount.setValue ((rt.amount + 1.0f) * 0.5f);
        r.amount.defaultValue = 0.75f;
        r.knob.setValue ((rt.amount + 1.0f) * 0.5f);
        r.knob.defaultValue = 0.75f;
        if (knobs)
        {
            // "TRACK 1 TAPE ECHO: FEEDBACK": the owner on the key, the control on the knob
            const juce::String full (rt.name);
            const int colon = full.lastIndexOf (": ");
            r.name.setButtonText (colon > 0 ? full.substring (0, colon) : full);
            r.knob.setLabel (colon > 0 ? full.substring (colon + 2) : juce::String ("AMOUNT"));
            r.name.textScale = 0.62f;
        }
        else { r.name.setButtonText (juce::String (rt.name)); r.name.textScale = 1.0f; }
    }
    addBtn.setEnabled (md.routes() < kModRoutes);
    if (layoutChanged) resized();
    repaint();
}

void ModPage::tick()
{
    bool changed = false;
    for (int m = 0; m < kMods; ++m)
    {
        const float v = proc.player.mixer().mods.uiOut[m].load (std::memory_order_relaxed);
        if (std::abs (v - shown[m]) > 0.003f) { shown[m] = v; changed = true; }
    }
    if (changed) repaint();
}

// ---------------------------------------------------------------- drawing
void ModPage::paint (juce::Graphics& g)
{
    const float px = Theme::px;
    const auto& P = Theme::palFor (*this);
    const juce::Colour accent = Theme::skin.accentMod;
    auto meter = [&] (juce::Rectangle<float> r, float v, bool bipolar)
    {
        g.setColour (P.paper); g.fillRect (r);
        Theme::bevel (g, r, false, std::max (1.0f, px * 0.5f), P);
        auto in = r.reduced (px);
        g.setColour (accent);
        if (bipolar)
        {
            const float c = in.getCentreX(), x = c + in.getWidth() * 0.5f * juce::jlimit (-1.0f, 1.0f, v);
            g.fillRect (juce::Rectangle<float> (std::min (c, x), in.getY(), std::abs (x - c) + 1.0f, in.getHeight()));
            g.setColour (P.ink); g.fillRect (c - px * 0.5f, in.getY(), px, in.getHeight());
        }
        else g.fillRect (in.withWidth (in.getWidth() * juce::jlimit (0.0f, 1.0f, v)));
    };
    if (polar())
    {
        // (owner, 13 Dec 2026) the FX device's modules: a recessed band, its border in POLAR's modulation colour
        namespace M = modern;
        const auto& T = M::live();
        for (auto fr : { paramsFrame, routesFrame })
        {
            if (fr.isEmpty()) continue;
            const auto frame = fr.toFloat().expanded (px * 3.0f, px * 2.0f);
            g.setColour (juce::Colours::black.withAlpha (0.22f));
            g.fillRoundedRectangle (frame, px * 2.0f);
            juce::Path edge; edge.addRoundedRectangle (frame, px * 2.0f);
            M::paint::glowStroke (g, edge, T.mod, T.s (1), T.s (4), 0.10f);
            g.setColour (T.mod.withAlpha (0.38f));
            g.strokePath (edge, juce::PathStrokeType (std::max (1.0f, T.s (1.1f))));
        }
    }
    const auto& mods = proc.song.mixer.mods;
    for (int m = 0; m < kMods; ++m)
        if (mods.mod[m].on() && modBtn[m]->isVisible()) meter (listMeters[m], shown[m], modBipolar (mods.mod[m]));
    if (const auto full = capacityText(); full.isNotEmpty()) PixelFont::drawLeft (g, full, capacityArea, px, P.ink);
    const auto& md = cur();
    if (md.on())
    {
        meter (meterArea, shown[sel], modBipolar (md));
        PixelFont::drawLeft (g, "NOW", infoArea, px, P.ink);
    }
    if (md.source == ModSource::Stepper)
    {
        // the steps: bars to draw with the mouse; the one playing lit
        const int steps = 1 + fxChoice (md.p[1], kModSteps);
        const int now = proc.player.mixer().mods.uiStep[sel].load (std::memory_order_relaxed);
        const float w = stepsArea.getWidth() / kModSteps;
        for (int i = 0; i < kModSteps; ++i)
        {
            auto cell = juce::Rectangle<float> (stepsArea.getX() + i * w, stepsArea.getY(), w, stepsArea.getHeight()).reduced (px * 0.5f, 0);
            g.setColour (P.paper); g.fillRect (cell);
            Theme::bevel (g, cell, false, std::max (1.0f, px * 0.5f), P);
            auto in = cell.reduced (px);
            const float h = in.getHeight() * md.steps[i];
            g.setColour (i >= steps ? P.ink.withAlpha (0.25f) : (i == now && proc.player.isPlaying() ? accent : P.ink));
            g.fillRect (in.withTop (in.getBottom() - h));
        }
    }
    if (md.source == ModSource::Macro)
        PixelFont::drawLeft (g, "V / J MOVE IT:", macroInfo, px, P.ink);
    const int n = md.routes();
    PixelFont::drawLeft (g, ! md.on() ? juce::String ("PICK A SOURCE, THEN ADD TARGETS")
                                      : n == 0 ? juce::String ("NO TARGETS YET")
                                               : "TARGETS (" + juce::String (n) + " OF 8)", routesHead, px, P.ink);
}

void ModPage::resized()
{
    const float px = Theme::px;
    const int rowH = (int) (px * 11), bigH = (int) (px * 13);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    auto r = getLocalBounds();
    // the list: 16 at a time (D8), the banks above them, then (when all are in use) the reason no new one can be added
    auto list = r.removeFromLeft (charsW (31));
    const int extra = kModBanks > 1 ? (polar() ? 5 : 4) : 2;   // (the banks' row, the capacity line, SMOOTH FX MOVES, OVERVIEW; POLAR: MIXER MODULATION whole too - cut short in the other skins until their alignment)
    const int lh = std::min (rowH, (list.getHeight() - gap * (kModsShown - 1 + extra * 2)) / (kModsShown + extra));
    if (kModBanks > 1)
    {
        auto banks = list.removeFromTop (lh); list.removeFromTop (gap * 2);
        const int bw = (banks.getWidth() - gap * (kModBanks - 1)) / kModBanks;
        for (int b = 0; b < kModBanks; ++b) { bankBtn[b]->setBounds (banks.removeFromLeft (bw)); banks.removeFromLeft (gap); }
    }
    for (int m = 0; m < kMods; ++m)
    {
        auto row = list.withHeight (lh).translated (0, (m % kModsShown) * (lh + gap));
        listMeters[m] = row.removeFromRight (charsW (4)).reduced (0, (int) px * 2).toFloat();
        row.removeFromRight (gap);
        modBtn[m]->setBounds (row);
    }
    list.removeFromTop (kModsShown * (lh + gap) + gap);
    capacityArea = list.removeFromTop (lh).toFloat();
    list.removeFromTop (gap);
    smoothBtn.setBounds (list.removeFromTop (lh).withTrimmedRight (charsW (4) + gap));   // (WP7 / D3: the song's switch)
    list.removeFromTop (gap);
    overviewBtn.setBounds (list.removeFromTop (lh).withTrimmedRight (charsW (4) + gap));   // (MOD-V4 B)
    list.removeFromTop (gap);
    mixerModBtn.setBounds (list.removeFromTop (lh).withTrimmedRight (charsW (4) + gap));   // (M-5)
    r.removeFromLeft (gap * 6);
    overview->setBounds (r);   // (over the selected modulator's controls while shown)
    // the selected one: its source and what it's doing now
    auto top = r.removeFromTop (rowH);
    sourceBtn.setBounds (top.removeFromLeft (charsW (19))); top.removeFromLeft (gap);
    clearBtn.setBounds (top.removeFromLeft (charsW (6))); top.removeFromLeft (gap);
    bypassBtn.setBounds (top.removeFromLeft (charsW (7))); top.removeFromLeft (gap);
    allSettingsBtn.setBounds (top.removeFromLeft (charsW (15))); top.removeFromLeft (gap * 4);   // (M-5; shown only when there is an effect to open)
    infoArea = top.removeFromLeft (charsW (4)).toFloat();
    meterArea = top.withWidth (std::min (top.getWidth(), charsW (30))).toFloat();
    r.removeFromTop (gap * 3);
    const auto& md = cur();
    const auto& ps = modParams (md.source);
    const int n = std::min ((int) ps.size(), kModParams);
    paramsFrame = {}; routesFrame = {};
    if (polar()) { layoutPolar (r, n); return; }
    for (int i = 0; i < kModParams; ++i) { param[i]->rotary = false; param[i]->knob = false; }   // (another skin: as before)
    // its controls (up to 6, in a column)
    auto area = r.withWidth (std::min (r.getWidth(), charsW (72)));
    for (int i = 0; i < n; ++i)
    {
        auto row = area.removeFromTop (bigH); area.removeFromTop (gap * 2);
        if (ps[(size_t) i].toggle) paramToggle[i]->setBounds (row.withWidth (charsW (14)));
        else param[i]->setBounds (row);
    }
    r.removeFromTop (n * (bigH + gap * 2) + gap);
    stepsArea = {};
    if (md.source == ModSource::Stepper) { stepsArea = r.removeFromTop ((int) (px * 36)).withWidth (std::min (r.getWidth(), charsW (100))).toFloat(); r.removeFromTop (gap * 3); }
    if (md.source == ModSource::Macro)
    {
        auto row = r.removeFromTop (rowH);
        macroInfo = row.removeFromLeft (charsW (15)).toFloat();
        macroTrack.setBounds (row.removeFromLeft (macroTrack.preferredWidth (px))); row.removeFromLeft (gap * 2);
        macroA.setBounds (row.removeFromLeft (charsW (11))); row.removeFromLeft (gap);
        macroB.setBounds (row.removeFromLeft (charsW (11)));
        r.removeFromTop (gap * 3);
    }
    // its targets
    auto head = r.removeFromTop (rowH);
    addBtn.setBounds (head.removeFromRight (charsW (13)));
    routesHead = head.toFloat();
    r.removeFromTop (gap * 2);
    for (int k = 0; k < kModRoutes; ++k)
    {
        auto row = r.removeFromTop (rowH); r.removeFromTop (gap);
        auto& rw = *rows[k];
        rw.remove.setBounds (row.removeFromRight (charsW (1) + gap)); row.removeFromRight (gap);
        rw.amount.setBounds (row.removeFromRight (std::min (charsW (24), row.getWidth() / 3))); row.removeFromRight (gap * 2);
        rw.name.setBounds (row);
    }
}

// (Test Build 6, owner 13 Dec 2026) POLAR: the selected modulator's controls as the FX device's knobs and keys in its cells
// (12 units, MixerPage::fxDialUnits, never sized from how many there are) in a module of their own; the STEPPER's steps and
// the MACRO's keys as before; the targets four to a row, each its owner's key over the control's bipolar AMOUNT knob
void ModPage::layoutPolar (juce::Rectangle<int> r, int n)
{
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    const int cw = (int) (px * std::max (MixerPage::fxDialUnits / 0.9f + 6.0f, 38.0f)), ch = (int) (px * (MixerPage::fxDialUnits / 0.9f + 19.5f));
    const auto& ps = modParams (cur().source);
    auto area = r.withTrimmedLeft ((int) (px * 3)).withTrimmedRight ((int) (px * 3));
    const int cols = std::max (1, (area.getWidth() + gap * 2) / (cw + gap * 2));
    int c = 0, k = 0;
    for (int i = 0; i < n; ++i)
    {
        const bool tog = ps[(size_t) i].toggle;
        const int span = tog && cols >= 2 && charsW (12) > cw ? 2 : 1;
        if (c + span > cols) { c = 0; ++k; }
        const auto cell = juce::Rectangle<int> (area.getX() + c * (cw + gap * 2), area.getY() + (int) (px * 2) + k * (ch + gap * 2), cw * span + gap * 2 * (span - 1), ch);
        param[i]->rotary = true; param[i]->knob = true; param[i]->dialPx = MixerPage::fxDialUnits;
        if (tog) paramToggle[i]->setBounds (cell.withSizeKeepingCentre (std::min (cell.getWidth(), charsW (12)), rowH + (int) px * 4));
        else param[i]->setBounds (cell);
        paramsFrame = paramsFrame.isEmpty() ? cell : paramsFrame.getUnion (cell);
        c += span;
    }
    if (! paramsFrame.isEmpty()) r.removeFromTop (paramsFrame.getBottom() - r.getY() + gap * 4);
    stepsArea = {};
    const auto& md = cur();
    if (md.source == ModSource::Stepper) { stepsArea = r.removeFromTop ((int) (px * 30)).withWidth (std::min (r.getWidth(), charsW (100))).toFloat(); r.removeFromTop (gap * 3); }
    if (md.source == ModSource::Macro)
    {
        auto row = r.removeFromTop (rowH);
        macroInfo = row.removeFromLeft (charsW (15)).toFloat();
        macroTrack.setBounds (row.removeFromLeft (macroTrack.preferredWidth (px))); row.removeFromLeft (gap * 2);
        macroA.setBounds (row.removeFromLeft (charsW (11))); row.removeFromLeft (gap);
        macroB.setBounds (row.removeFromLeft (charsW (11)));
        r.removeFromTop (gap * 3);
    }
    auto head = r.removeFromTop (rowH);
    addBtn.setBounds (head.removeFromRight (charsW (13)));
    routesHead = head.toFloat();
    r.removeFromTop (gap * 3);
    auto grid = r.withTrimmedLeft ((int) (px * 3)).withTrimmedRight ((int) (px * 3));
    const int perRow = 4;
    const int w = std::max (cw, (grid.getWidth() - gap * 2 * (perRow - 1)) / perRow);
    const int keyH = (int) (px * 9);
    int shown = 0;
    for (int j = 0; j < kModRoutes; ++j)
    {
        auto& rw = *rows[j];
        if (! rw.knob.isVisible()) continue;
        const auto cell = juce::Rectangle<int> (grid.getX() + (shown % perRow) * (w + gap * 2), grid.getY() + (shown / perRow) * (keyH + gap + ch + gap * 2), w, keyH + gap + ch);
        rw.name.setBounds (cell.withHeight (keyH));
        rw.knob.dialPx = MixerPage::fxDialUnits;
        rw.knob.setBounds (cell.withTrimmedTop (keyH + gap).withSizeKeepingCentre (cw, ch));
        routesFrame = routesFrame.isEmpty() ? cell : routesFrame.getUnion (cell);
        ++shown;
    }
}

void ModPage::stepAt (juce::Point<float> p, bool merge)
{
    if (stepsArea.isEmpty()) return;
    const int i = juce::jlimit (0, kModSteps - 1, (int) ((p.x - stepsArea.getX()) / (stepsArea.getWidth() / kModSteps)));
    const float v = 1.0f - (p.y - stepsArea.getY() - Theme::px) / std::max (1.0f, stepsArea.getHeight() - Theme::px * 2);
    setStep (i, v, merge);
}

void ModPage::mouseDown (const juce::MouseEvent& e)
{
    dragStep = stepsArea.contains (e.position) ? 1 : -1;
    if (dragStep > 0) stepAt (e.position, false);
}

void ModPage::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStep > 0) stepAt (e.position, true);
}
} // namespace prv::ui
