// Paula's Revenge - graphical AUTOMATION (see AutomationPanel.h)
#include "modern/ModernTheme.h"
#include "../engine/DrumLab.h"
#include "AutomationPanel.h"
#include "modern/PolarPage.h"
#include "../engine/DuckRules.h"
#include "../engine/MixRouting.h"
#include "../engine/GearMaps.h"
#include "../engine/BuiltinSynths.h"
#include "ModPage.h"
#include "MixerPage.h"
#include "../engine/Modulation.h"
#include "../engine/FxIdentity.h"
#include "PatternEditor.h"

namespace prv::ui
{
std::vector<AutoPoint> AutomationPanel::clip;

// (CP8 review B) the lane this panel shows and edits for a target: the current effect's - never one a removed or replaced effect left
// on the slot (that one is kept, silent, until its effect is back or it is cleared from the FX-slot menu)
AutoLane* AutomationPanel::curLane (Block& b, int target, int param) const
{
    for (auto& l : b.lanes)
        if (l.target == target && l.param == param && (target >= kTotalSlots || fxid::ofCurrent (proc.song.mixer, target, l.fxId))) return &l;
    return nullptr;
}
const AutoLane* AutomationPanel::curLane (const Block& b, int target, int param) const { return curLane (const_cast<Block&> (b), target, param); }

namespace
{
    // (v0.86) a built-in synth's controls in the list: each by its own name - "CUTOFF" - with its layer (PAD's A-D) or its
    // box only where two share a name ("A LEVEL", "LFO 2 RATE"), so the list stays short enough to read whole
    std::vector<juce::String> builtinLabels (const std::vector<SynthParam>& ps)
    {
        std::vector<juce::String> layer (ps.size()), box (ps.size()), out (ps.size());
        for (size_t i = 0; i < ps.size(); ++i)
        {
            juce::String sec (ps[i].section), tab, b = sec;
            if (sec.contains (">")) { tab = sec.upToFirstOccurrenceOf (">", false, false); b = sec.fromFirstOccurrenceOf (">", false, false); }
            if (tab.contains (":")) tab = tab.fromFirstOccurrenceOf (":", false, false);
            if (tab.contains ("|")) tab = tab.upToFirstOccurrenceOf ("|", false, false);
            if (tab.startsWith ("LAYER ") && tab.length() == 7) layer[i] = tab.getLastCharacters (1);
            if (b.startsWith ("LAYER ") && b.length() == 7) { layer[i] = b.getLastCharacters (1); b = {}; }
            box[i] = b.toUpperCase();
            out[i] = juce::String (ps[i].name).toUpperCase();
        }
        auto dupes = [&] (size_t i) { int n = 0; for (const auto& o : out) if (o == out[i]) ++n; return n > 1; };
        std::vector<bool> d (ps.size());
        for (size_t i = 0; i < ps.size(); ++i) d[i] = dupes (i);
        for (size_t i = 0; i < ps.size(); ++i) if (d[i] && layer[i].isNotEmpty()) out[i] = layer[i] + " " + out[i];
        for (size_t i = 0; i < ps.size(); ++i) d[i] = dupes (i);
        // (a box's name, short: "ENV ATTACK" not "ENVELOPE ATTACK")
        auto shortBox = [] (juce::String b)
        {
            static const char* m[][2] = { { "MORPH FILTER", "MORPH" }, { "MORPH ENV", "M ENV" }, { "MORPH LFO", "M LFO" }, { "FILTER 2", "F2" },
                                          { "OSCILLATORS", "OSC" }, { "OSCILLATOR", "OSC" }, { "ENVELOPE", "ENV" }, { "CHORUS + ECHO", "CHORUS" }, { "FLANGER", "FLANGE" } };
            for (auto& x : m) if (b == x[0]) return juce::String (x[1]);
            return b;
        };
        for (size_t i = 0; i < ps.size(); ++i) if (d[i] && box[i].isNotEmpty() && box[i] != out[i]) out[i] = shortBox (box[i]) + " " + out[i];
        // still long: the usual synth shorthand (the status line and the panel's title give the whole name)
        for (auto& o : out)
            if (o.length() > 12)
                o = o.replace ("FEEDBACK", "FDBK").replace ("RELEASE", "REL").replace ("SUSTAIN", "SUS").replace ("ATTACK", "ATK");
        return out;
    }

    juce::String builtinLabel (const std::vector<SynthParam>& ps, int i)
    {
        const auto l = builtinLabels (ps);
        return i >= 0 && i < (int) l.size() ? l[(size_t) i] : juce::String ("#") + juce::String (i);
    }

    juce::String fullName (PaulaProcessor& proc, int target, int param)
    {
        if (target >= kModMacroBase && target < kModMacroBase + kMods) return "MOD " + juce::String (target - kModMacroBase + 1) + " MACRO";
        if (isModModTarget (target)) return "MOD " + juce::String (target - kModModBase + 1) + " " + juce::String (modLinkParamName (proc.song.mixer.mods, target - kModModBase, param));   // (D8)
        if (target >= kInstMacroBase && target < kInstMacroBase + kMixInstruments * kInstMacros)
            return "INSTRUMENT " + juce::String::toHexString ((target - kInstMacroBase) / kInstMacros + 1).toUpperCase().paddedLeft ('0', 2)
                 + " MACRO " + juce::String ((target - kInstMacroBase) % kInstMacros + 1);
        if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMaxInstruments)
        {
            const int ins = target - kAutoInstrumentBase;
            juce::String p = "#" + juce::String (param);
            const auto& bi = proc.song.instruments[(size_t) ins];
            if (bi.isDrumLab() && param >= 0) p = "DRUM LAB " + juce::String (drumParamName (*bi.kit.get(), param / kDrumLaneParams, param % kDrumLaneParams));   // (item 34)
            else if (bi.isBuiltin() && param >= 0 && param < (int) builtinParams (bi.pluginKey).size())
                p = juce::String (bi.pluginName).toUpperCase() + " " + builtinLabel (builtinParams (bi.pluginKey), param);
            else if (auto* s = proc.synthAt (ins)) p = prv::PluginHost::parameterName (s->instance(), param).toUpperCase();
            else if (param >= kGearAutoBase)
                if (const auto* map = gearMap (proc.song.instruments[(size_t) ins].midiGear))
                    if (param - kGearAutoBase < (int) map->params.size()) p = juce::String (map->params[(size_t) (param - kGearAutoBase)].label());
            return "INSTRUMENT " + juce::String::toHexString (ins + 1).toUpperCase().paddedLeft ('0', 2) + ": " + p;
        }
        return ModPage::targetName (proc, target, param);
    }
}

AutomationPanel::AutomationPanel (PaulaProcessor& p) : proc (p)
{
    getProperties().set ("prvModern", true);   // (Beta 2: drawn in the MUTATOR / POLAR design system under those skins)
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (false);
    targetList.getNumRows = [this] { return (int) list.size(); };
    targetList.getRowText = [this] (int r)
    {
        if (r < 0 || r >= (int) list.size()) return juce::String();
        const auto* b = block() >= 0 ? &proc.song.blocks[(size_t) block()] : nullptr;
        const auto* l = b ? curLane (*b, list[(size_t) r].target, list[(size_t) r].param) : nullptr;
        juce::ignoreUnused (l);
        return "  " + list[(size_t) r].shortName;   // (Test Build 4: the star is drawn in the gutter, cyan or grey: getRowStar)
    };
    // (Test Build 4, issue #3) stars only here, in the AUTOMATION list: cyan an envelope that plays, grey one bypassed
    targetList.getRowStar = [this] (int r)
    {
        if (r < 0 || r >= (int) list.size() || block() < 0) return juce::Colours::transparentBlack;
        const auto* l = curLane (proc.song.blocks[(size_t) block()], list[(size_t) r].target, list[(size_t) r].param);
        if (l == nullptr || l->points.empty()) return juce::Colours::transparentBlack;
        return l->bypass ? bypassedStar() : activeStar();
    };
    targetList.onClick = [this] (int r, const juce::MouseEvent& e)
    {
        selectTarget (r);
        grabKeyboardFocus();
        if (e.mods.isPopupMenu()) showRowMenu (r);
    };
    addAndMakeVisible (targetList);
    onlyBtn.onClick = [this] { setAutomatedOnly (onlyBtn.getToggleState()); };
    for (int i = 0; i < 3; ++i)
    {
        shapeBtn[i].setClickingTogglesState (false);
        shapeBtn[i].onClick = [this, i] { setShape ((AutoShape) i); };
    }
    drawBtn.setClickingTogglesState (false);
    lineBtn.setClickingTogglesState (false);
    drawBtn.onClick = [this] { setTool (tool == Tool::Draw ? Tool::Edit : Tool::Draw); };
    lineBtn.onClick = [this] { setTool (tool == Tool::Line ? Tool::Edit : Tool::Line); };
    snapBtn.onClick = [this] { setSnap (snap == Snap::Lines ? Snap::Beats : snap == Snap::Beats ? Snap::Off : Snap::Lines); };
    hideBtn.onClick = [this] { if (onClose) onClose(); }; hideBtn.setTooltip ("CLOSE THE AUTOMATION PANEL"); addChildComponent (hideBtn);
    copyBtn.onClick = [this] { copyLane(); };
    pasteBtn.onClick = [this] { pasteLane(); };
    clearBtn.onClick = [this] { clearLane(); };
    for (auto* c : std::initializer_list<juce::Component*> { &onlyBtn, &shapeBtn[0], &shapeBtn[1], &shapeBtn[2], &drawBtn, &lineBtn, &snapBtn, &copyBtn, &pasteBtn, &clearBtn })
        addAndMakeVisible (c);
    refresh();
}

int AutomationPanel::block() const
{
    const int b = proc.editorState.block;
    return b >= 0 && b < (int) proc.song.blocks.size() ? b : -1;
}

int AutomationPanel::lines() const { return block() >= 0 ? std::max (1, proc.song.blocks[(size_t) block()].lines) : 64; }

const AutoLane* AutomationPanel::lane() const
{
    if (block() < 0 || selRow < 0 || selRow >= (int) list.size()) return nullptr;
    return curLane (proc.song.blocks[(size_t) block()], list[(size_t) selRow].target, list[(size_t) selRow].param);
}

// ---------------------------------------------------------------- the list
void AutomationPanel::rebuildList()
{
    const Target keep = selRow >= 0 && selRow < (int) list.size() ? list[(size_t) selRow] : Target {};
    list.clear();
    const int t = juce::jlimit (0, std::max (0, proc.song.numTracks - 1), proc.editorState.track);
    const auto* b = block() >= 0 ? &proc.song.blocks[(size_t) block()] : nullptr;
    const auto words = juce::StringArray::fromTokens (query.toUpperCase(), " ", "");
    auto add = [&] (int target, int param, const juce::String& shortName)
    {
        Target x { target, param, fullName (proc, target, param), shortName };
        if (automatedOnly)
        {
            const auto* l = b ? curLane (*b, target, param) : nullptr;
            if (l == nullptr || l->points.empty()) return;
        }
        for (const auto& w : words) if (! x.name.contains (w) && ! x.shortName.contains (w)) return;
        list.push_back (x);
    };
    add (kModStripBase + t, 0, "VOLUME");
    add (kModStripBase + t, 1, "SEND A");
    add (kModStripBase + t, 2, "SEND B");
    // (CP16 review s7) the groups' strips: the groups this track goes through, every group something goes into, and any group with a
    // lane in this block. A group's send that couldn't move without making a loop isn't offered (the right-click says why)
    {
        const auto& mx = proc.song.mixer;
        bool want[kGroups] {};
        int d = t >= 0 && t < kMixTracks ? mx.trackDest[t] : 0;
        for (int hop = 0; d > 0 && d <= kGroups && hop < kGroups; ++hop, d = mx.group[d - 1].dest) want[d - 1] = true;
        for (int g = 0; g < kGroups; ++g) want[g] = want[g] || mixroute::fed (mx, g);
        if (b != nullptr) for (const auto& l : b->lanes) if (isGroupStripTarget (l.target)) want[l.target - kModGroupStripBase] = true;
        const uint32_t moved = proc.song.movedGroupSends();
        for (int g = 0; g < kGroups; ++g)
        {
            if (! want[g]) continue;
            const int tg = kModGroupStripBase + g;
            const juce::String gn = "G" + juce::String (g + 1) + " ";
            add (tg, 0, gn + "VOLUME");
            for (int r = 0; r < kReturns; ++r)
                if (! mixroute::movingSendRefused (mx, moved, tg, 1 + r) && ! duckrules::movingSendRefused (mx, proc.song.movedTrackSends(), moved, tg, 1 + r))   // (CP18 review s2: rule 1 too)
                    add (tg, 1 + r, gn + (r == 0 ? "SEND A" : "SEND B"));
            add (tg, 3, gn + "BALANCE");
        }
    }
    auto addSlot = [&] (int slot, const juce::String& prefix)
    {
        const auto& s = proc.song.mixer.slot (slot);
        if (s.type == FxType::None) return;
        if (s.type == FxType::Plugin)
        {
            auto* pe = proc.pluginAt (slot);
            if (pe == nullptr) return;
            const int n = std::min (pe->instance().getParameters().size(), 4096);   // (v0.86: all of them)
            for (int i = 0; i < n; ++i)
                add (slot, i, prefix + juce::String (s.pluginName).toUpperCase().substring (0, 6) + " " + prv::PluginHost::parameterName (pe->instance(), i).toUpperCase());
            return;
        }
        const auto& ps = fxParams (s.type);
        for (int i = 0; i < (int) ps.size(); ++i)
            if (ps[(size_t) i].target()) add (slot, i, prefix + juce::String (fxShortName (s.type)) + " " + juce::String (ps[(size_t) i].name));   // (Test Build 6: not the GATE's steps)
    };
    for (int k = 0; k < kChannelInserts; ++k) addSlot (trackSlot (t, k), juce::String (k + 1) + " ");
    // (mixer stage 6) the inserts of the group this track goes to, and of the groups that one goes through
    {
        const auto& mx = proc.song.mixer;
        int d = t >= 0 && t < kMixTracks ? mx.trackDest[t] : 0;
        for (int hop = 0; d > 0 && d <= kGroups && hop < kGroups; ++hop, d = mx.group[d - 1].dest)
            for (int k = 0; k < kChannelInserts; ++k) addSlot (groupSlot (d - 1, k), "G" + juce::String (d) + " ");
    }
    // (v0.86) the send buses' and the master's inserts, whichever track
    for (int r = 0; r < kReturns; ++r)
        for (int k = 0; k < kChannelInserts; ++k) addSlot (returnSlot (r, k), juce::String (r == 0 ? "BUS A " : "BUS B "));
    for (int k = 0; k < kChannelInserts; ++k) addSlot (masterSlot (k), "MASTER ");
    // the instrument being played: its own inserts, and a plug-in's own parameters
    const int ins = juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument);
    const juce::String insName = "I" + juce::String::toHexString (ins + 1).toUpperCase().paddedLeft ('0', 2) + " ";
    for (int k = 0; k < kInstMacros; ++k)
        if (proc.song.mixer.instMacro[ins][k].routes() > 0) add (kInstMacroBase + ins * kInstMacros + k, 0, insName + "MACRO " + juce::String (k + 1));
    for (int k = 0; k < kInstInserts; ++k) addSlot (instrumentSlot (ins, k), insName);
    // a MIDI-out instrument's GEAR: every control, by name (sent to the synth as the lane moves)
    {
        const auto& in = proc.song.instruments[(size_t) ins];
        if (in.isMidiOut())
            if (const auto* map = gearMap (in.midiGear))
                for (size_t n = 0; n < map->params.size() && n < 256; ++n)
                    add (kAutoInstrumentBase + ins, kGearAutoBase + (int) n, insName + juce::String (map->params[n].label()));
    }
    // (v0.86) a built-in synth's controls: every one, by box and name
    {
        const auto& in = proc.song.instruments[(size_t) ins];
        if (in.isBuiltin())
        {
            const auto& ps = builtinParams (in.pluginKey);
            if (in.isDrumLab())   // (item 34: what the lanes have)
            {
                for (int n = 0; n < (int) ps.size(); ++n) if (const int l = n / kDrumLaneParams, k = n % kDrumLaneParams; drumParamMoves (*in.kit.get(), l, k)) add (kAutoInstrumentBase + ins, n, insName + juce::String (drumParamName (*in.kit.get(), l, k)));
            }
            const auto labels = in.isDrumLab() ? std::vector<juce::String> {} : builtinLabels (ps);
            if (! in.isDrumLab()) for (int n = 0; n < (int) ps.size(); ++n) add (kAutoInstrumentBase + ins, n, insName + labels[(size_t) n]);
        }
    }
    if (auto* sy = proc.synthAt (ins))
    {
        const int n = std::min (sy->instance().getParameters().size(), 4096);
        for (int i = 0; i < n; ++i) add (kAutoInstrumentBase + ins, i, insName + prv::PluginHost::parameterName (sy->instance(), i).toUpperCase());
    }
    for (int m = 0; m < kMods; ++m)
        if (proc.song.mixer.mods.mod[m].source == ModSource::Macro) add (kModMacroBase + m, 0, "MOD " + juce::String (m + 1) + " MACRO");
    // (D8) the modulators' own controls that can move: their continuous knobs and their routes' AMOUNTS
    for (int m = 0; m < kMods; ++m)
    {
        const auto& md = proc.song.mixer.mods.mod[m];
        if (! md.on()) continue;
        for (int i = 0; i < kModModParams; ++i)
            if (modModulatable (md.source, i) && (i < kModParams || md.route[i - kModParams].valid()))
                add (kModModBase + m, i, "MOD " + juce::String (m + 1) + " " + juce::String (modLinkParamName (proc.song.mixer.mods, m, i)));
    }
    // stay on the same control if it's still there
    selRow = 0;
    for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].target == keep.target && list[(size_t) i].param == keep.param) selRow = i;
    if (list.empty()) selRow = -1;
    targetList.selected = std::max (0, selRow);
}

bool AutomationPanel::follow (int target, int param)
{
    // (PW.9, PB-034: already the one shown - nothing to do; found in the list - selecting it makes the list again)
    if (selRow >= 0 && selRow < (int) list.size() && list[(size_t) selRow].target == target && list[(size_t) selRow].param == param && shownTrack == proc.editorState.track && shownBlock == block()) return true;
    rebuildList();
    for (int i = 0; i < (int) list.size(); ++i)
        if (list[(size_t) i].target == target && list[(size_t) i].param == param)
        {
            if (i != selRow) { selectTarget (i); targetList.ensureVisible (i); repaint(); }
            return true;
        }
    return show (target, param);
}

bool AutomationPanel::show (int target, int param)
{
    // (v0.86) a control's right-click AUTOMATE: its envelope, picked in the list
    query = {}; automatedOnly = false; onlyBtn.setToggleState (false, juce::dontSendNotification);
    rebuildList();
    for (int i = 0; i < (int) list.size(); ++i)
        if (list[(size_t) i].target == target && list[(size_t) i].param == param)
        {
            selectTarget (i);
            targetList.ensureVisible (i);
            repaint();
            return true;
        }
    return false;
}

void AutomationPanel::refresh()
{
    shownBlock = block(); shownTrack = proc.editorState.track;
    rebuildList();
    const auto* l = lane();
    const AutoShape sh = l != nullptr ? l->shape : newShape;
    for (int i = 0; i < 3; ++i) shapeBtn[i].setToggleState ((int) sh == i, juce::dontSendNotification);
    drawBtn.setToggleState (tool == Tool::Draw, juce::dontSendNotification);
    lineBtn.setToggleState (tool == Tool::Line, juce::dontSendNotification);
    snapBtn.setButtonText (snap == Snap::Lines ? "SNAP: LINES" : snap == Snap::Beats ? "SNAP: BEATS" : "SNAP: OFF");
    onlyBtn.setToggleState (automatedOnly, juce::dontSendNotification);
    copyBtn.setEnabled (l != nullptr && ! l->points.empty());
    pasteBtn.setEnabled (! clip.empty() && selRow >= 0);
    clearBtn.setEnabled (l != nullptr);
    targetList.repaint();
    repaint();
}

void AutomationPanel::tick()
{
    if (block() != shownBlock || proc.editorState.track != shownTrack) { selPoint = -1; refresh(); }
    float p = -1;
    if (proc.player.uiEnvBlock.load (std::memory_order_relaxed) == block()) p = proc.player.uiEnvPos.load (std::memory_order_relaxed);
    if (std::abs (p - playPos) > 0.01f) { playPos = p; repaint (graph.toNearestInt().expanded (4)); }
}

void AutomationPanel::selectTarget (int row)
{
    selRow = row >= 0 && row < (int) list.size() ? row : -1;
    targetList.selected = std::max (0, selRow);
    selPoint = -1;
    if (selRow >= 0 && onStatus) onStatus ("AUTOMATION: " + list[(size_t) selRow].name);
    refresh();
}

void AutomationPanel::setTool (Tool t) { tool = t; refresh(); if (onStatus) onStatus (t == Tool::Draw ? "DRAW: DRAG ACROSS THE GRAPH TO PAINT POINTS" : t == Tool::Line ? "LINE: DRAG A STRAIGHT RAMP" : "EDIT: DOUBLE-CLICK ADDS OR REMOVES A POINT, DRAG MOVES ONE"); }
void AutomationPanel::setSnap (Snap s) { snap = s; refresh(); }
void AutomationPanel::setQuery (const juce::String& q) { query = q.toUpperCase(); rebuildList(); refresh(); }
void AutomationPanel::setAutomatedOnly (bool on) { automatedOnly = on; rebuildList(); refresh(); }

// ---------------------------------------------------------------- editing
AutoLane& AutomationPanel::laneForEdit (const juce::String& what, bool merge)
{
    proc.history.block (block(), "AUTOMATION " + what, merge);
    auto& b = proc.song.blocks[(size_t) block()];
    const auto& tg = list[(size_t) selRow];
    if (auto* l = curLane (b, tg.target, tg.param)) return *l;
    const std::string pid = proc.hostedParamId (tg.target, tg.param);   // (MOD-V4 C: a hosted parameter's lane knows its ID)
    proc.withLock ([&]
    {
        AutoLane l; l.target = tg.target; l.param = tg.param; l.shape = newShape; l.name = tg.name.toStdString(); l.paramId = pid;
        l.fxId = fxid::bindNow (proc.song, tg.target);   // (CP8 review B: bound to the effect chosen now - never passed on by a REPLACE)
        b.lanes.push_back (l);
    });
    return b.lanes.back();
}

void AutomationPanel::tidy (AutoLane& l)
{
    l.sort();
    for (auto& p : l.points) { p.pos = juce::jlimit (0.0f, (float) lines(), p.pos); p.value = juce::jlimit (0.0f, 1.0f, p.value); }
}

void AutomationPanel::setShape (AutoShape s)
{
    newShape = s;
    if (lane() != nullptr && block() >= 0)
    {
        auto& l = laneForEdit (s == AutoShape::Points ? "POINTS" : s == AutoShape::Lines ? "LINES" : "CURVES", false);
        proc.withLock ([&] { l.shape = s; });
    }
    refresh();
}

void AutomationPanel::copyLane()
{
    if (const auto* l = lane()) { clip = l->points; if (onStatus) onStatus ("COPIED " + juce::String ((int) clip.size()) + " POINTS"); }
    refresh();
}

void AutomationPanel::pasteLane()
{
    if (clip.empty() || selRow < 0 || block() < 0) return;
    auto& l = laneForEdit ("PASTE", false);
    proc.withLock ([&]
    {
        l.points.clear();
        for (const auto& p : clip) if (p.pos <= (float) lines()) l.points.push_back (p);
        tidy (l);
    });
    if (onStatus) onStatus ("PASTED ON " + list[(size_t) selRow].name);
    refresh();
}

bool AutomationPanel::laneBypassed (int target, int param) const
{
    const auto* l = block() >= 0 ? curLane (proc.song.blocks[(size_t) block()], target, param) : nullptr;
    return l != nullptr && l->bypass;
}

bool AutomationPanel::setLaneBypass (int target, int param, bool bypass)
{
    if (block() < 0) return false;
    auto* l = curLane (proc.song.blocks[(size_t) block()], target, param);
    if (l == nullptr || l->points.empty() || l->bypass == bypass) return false;
    proc.history.block (block(), bypass ? "AUTOMATION BYPASS" : "AUTOMATION ENABLE", false);
    proc.withLock ([&] { l->bypass = bypass; });   // (the player skips it from its next block; the control goes back to its own setting)
    if (onStatus) onStatus (juce::String (l->name).toUpperCase() + (bypass ? ": AUTOMATION BYPASSED - KEPT, NOT PLAYED (A GREY STAR)" : ": AUTOMATION ENABLED - PLAYED AGAIN (A CYAN STAR)"));
    targetList.repaint();
    repaint();
    return true;
}

bool AutomationPanel::clearLaneFor (int target, int param)
{
    if (block() < 0 || curLane (proc.song.blocks[(size_t) block()], target, param) == nullptr) return false;
    proc.history.block (block(), "AUTOMATION CLEAR", false);
    std::vector<AutoLane> gone;   // (freed after the lock)
    proc.withLock ([&]
    {
        auto& v = proc.song.blocks[(size_t) block()].lanes;
        for (auto it = v.begin(); it != v.end();)
            if (it->target == target && it->param == param) { gone.push_back (std::move (*it)); it = v.erase (it); } else ++it;
    });
    selPoint = -1;
    refresh();
    if (onStatus) onStatus ("AUTOMATION CLEARED (UNDO BRINGS IT BACK)");
    return true;
}

std::vector<MenuItem> AutomationPanel::laneMenuItems (int target, int param, std::function<void()> goTo)
{
    std::vector<MenuItem> items;
    const auto* l = block() >= 0 ? curLane (proc.song.blocks[(size_t) block()], target, param) : nullptr;
    if (l == nullptr || l->points.empty()) return items;
    if (goTo) items.push_back ({ "EDIT ITS AUTOMATION (THIS BLOCK)", goTo });
    if (l->bypass) items.push_back ({ "ENABLE ITS AUTOMATION (PLAY IT AGAIN)", [this, target, param] { setLaneBypass (target, param, false); } });
    else items.push_back ({ "BYPASS ITS AUTOMATION (KEEP IT, DON'T PLAY IT)", [this, target, param] { setLaneBypass (target, param, true); } });
    items.push_back ({ "CLEAR ITS AUTOMATION (THIS BLOCK)", [this, target, param] { clearLaneFor (target, param); } });
    return items;
}

void AutomationPanel::showRowMenu (int r)
{
    if (r < 0 || r >= (int) list.size()) return;
    const auto tg = list[(size_t) r];
    auto items = laneMenuItems (tg.target, tg.param, [this] { grabKeyboardFocus(); if (onStatus) onStatus ("AUTOMATION: " + selectedName() + " - DOUBLE-CLICK THE GRAPH TO ADD POINTS, OR DRAW"); });
    if (items.empty())
        items.push_back ({ "DRAW AN ENVELOPE FOR IT (DOUBLE-CLICK THE GRAPH, OR DRAW)", [this] { grabKeyboardFocus(); } });
    showMenu (tg.name, std::move (items));
}

bool AutomationPanel::recordedAsCommand (int target, int param) const
{
    for (int t = 0; t < kMixTracks; ++t)
        for (int k = 0; k < kTrackKnobs; ++k)
            if (proc.song.mixer.trackAuto[t][k].target == target && proc.song.mixer.trackAuto[t][k].param == param) return true;
    if (target >= kAutoInstrumentBase && target < kAutoInstrumentBase + kMaxInstruments)
        for (const auto& kn : proc.song.instruments[(size_t) (target - kAutoInstrumentBase)].knobs)
            if (kn.target == target && kn.param == param) return true;
    return false;
}

bool AutomationPanel::recordPoint (int target, int param, float value, const juce::String& name)
{
    const int b = proc.player.uiEnvBlock.load (std::memory_order_relaxed);
    const float pos = proc.player.uiEnvPos.load (std::memory_order_relaxed);
    if (b < 0 || b >= (int) proc.song.blocks.size() || pos < 0 || target < 0 || param < 0 || recordedAsCommand (target, param)) return false;
    if (mixroute::movingSendRefused (proc.song.mixer, proc.song.movedGroupSends(), target, param)) return false;   // (CP16 review s7)
    if (duckrules::movingSendRefused (proc.song.mixer, proc.song.movedTrackSends(), proc.song.movedGroupSends(), target, param)) return false;   // (CP18 review s2: a lane on a send is a route - rule 1)
    value = juce::jlimit (0.0f, 1.0f, value);
    if (std::find (recBlocks.begin(), recBlocks.end(), b) == recBlocks.end()) { proc.history.block (b, "RECORD AUTOMATION", false); recBlocks.push_back (b); }
    RecLast* last = nullptr;
    for (auto& r : recLast) if (r.block == b && r.target == target && r.param == param) last = &r;
    // (thinned: a point when the value moved, or a quarter of a line on)
    if (last != nullptr && last->pos <= pos && std::abs (last->value - value) < 0.004f && pos - last->pos < 0.25f) return true;
    auto& blk = proc.song.blocks[(size_t) b];
    const std::string pid = curLane (blk, target, param) == nullptr ? proc.hostedParamId (target, param) : std::string();   // (MOD-V4 C)
    proc.withLock ([&]
    {
        auto* l = curLane (blk, target, param);
        if (l == nullptr)
        {
            AutoLane nl; nl.target = target; nl.param = param; nl.shape = AutoShape::Lines; nl.name = name.toStdString(); nl.paramId = pid;
            nl.fxId = fxid::bindNow (proc.song, target);   // (CP8 review B)
            blk.lanes.push_back (std::move (nl));
            l = &blk.lanes.back();
        }
        // what this pass moves over is replaced: the points after the last one it wrote, up to here
        const float from = last != nullptr && last->pos <= pos ? last->pos : pos - 0.001f;
        l->points.erase (std::remove_if (l->points.begin(), l->points.end(), [&] (const AutoPoint& p) { return p.pos > from && p.pos <= pos; }), l->points.end());
        l->points.push_back ({ pos, value, 0.0f });
        l->sort();
    });
    if (last != nullptr) { last->pos = pos; last->value = value; }
    else recLast.push_back ({ b, target, param, pos, value });
    if (b == block()) { targetList.repaint(); repaint(); }
    return true;
}

void AutomationPanel::endRecordPass() { recBlocks.clear(); recLast.clear(); }

void AutomationPanel::clearLane()
{
    if (lane() == nullptr) return;
    proc.history.block (block(), "AUTOMATION CLEAR", false);
    const auto tg = list[(size_t) selRow];
    proc.withLock ([&]
    {
        auto& v = proc.song.blocks[(size_t) block()].lanes;
        v.erase (std::remove_if (v.begin(), v.end(), [&] (const AutoLane& l) { return l.target == tg.target && l.param == tg.param; }), v.end());
    });
    selPoint = -1;
    refresh();
}

// ---------------------------------------------------------------- coordinates
juce::Point<float> AutomationPanel::toScreen (double pos, float value) const
{
    const float pad = Theme::px * 3;
    const auto in = graph.reduced (pad);
    return { in.getX() + (float) (pos / lines()) * in.getWidth(), in.getBottom() - juce::jlimit (0.0f, 1.0f, value) * in.getHeight() };
}

double AutomationPanel::posAt (float x) const
{
    const auto in = graph.reduced (Theme::px * 3);
    return juce::jlimit (0.0, (double) lines(), (double) (x - in.getX()) / std::max (1.0f, in.getWidth()) * lines());
}

float AutomationPanel::valueAt (float y) const
{
    const auto in = graph.reduced (Theme::px * 3);
    return juce::jlimit (0.0f, 1.0f, (in.getBottom() - y) / std::max (1.0f, in.getHeight()));
}

double AutomationPanel::snapPos (double pos) const
{
    if (snap == Snap::Lines) return std::round (pos);
    if (snap == Snap::Beats) return std::round (pos / 4.0) * 4.0;
    return pos;
}

int AutomationPanel::pointNear (juce::Point<float> p) const
{
    const auto* l = lane();
    if (l == nullptr) return -1;
    int best = -1; float bestD = Theme::px * 5;
    for (int i = 0; i < (int) l->points.size(); ++i)
    {
        const float d = toScreen (l->points[(size_t) i].pos, l->points[(size_t) i].value).getDistanceFrom (p);
        if (d <= bestD) { bestD = d; best = i; }
    }
    return best;
}

juce::String AutomationPanel::valueText (float v) const
{
    if (selRow < 0 || selRow >= (int) list.size()) return {};
    const auto& tg = list[(size_t) selRow];
    if ((tg.target >= kModStripBase && tg.target < kModStripBase + kMixTracks) || isGroupStripTarget (tg.target))
    {
        if (tg.param == 0) { const float d0 = faderPosToDb (v), db = std::abs (d0) < 0.05f ? 0.0f : d0; return db <= -59.9f ? juce::String ("-INF") : juce::String (db, 1) + " DB"; }   // (NEW-066: never "-0.0")
        if (isGroupStripTarget (tg.target) && tg.param == 3) return mixmap::panText (juce::roundToInt (v * 255.0f));   // (CP16 review s7: BALANCE)
        return juce::String (juce::roundToInt (v * 100)) + "%";
    }
    if (tg.target >= 0 && tg.target < kTotalSlots)
    {
        const auto& s = proc.song.mixer.slot (tg.target);
        if (isBuiltinFx (s.type) && tg.param < kFxParams)
        {
            float tmp[kFxParams];
            std::copy (s.p, s.p + kFxParams, tmp);
            tmp[tg.param] = v;
            return juce::String (fxParamText (s.type, tg.param, tmp));
        }
    }
    return juce::String (juce::roundToInt (v * 100)) + "%";
}

// ---------------------------------------------------------------- mouse
void AutomationPanel::mouseMove (const juce::MouseEvent& e)
{
    setMouseCursor (e.position.y < kGrab * Theme::px ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}

void AutomationPanel::mouseDown (const juce::MouseEvent& e)
{
    drag = Drag::None;
    if (e.position.y < kGrab * Theme::px) { drag = Drag::Resize; resizeFrom = getHeight(); return; }
    if (searchArea.contains (e.position)) { grabKeyboardFocus(); return; }
    if (! graph.contains (e.position) || selRow < 0 || block() < 0) return;
    const double pos = snapPos (posAt (e.position.x));
    const float val = valueAt (e.position.y);
    if (tool == Tool::Draw)
    {
        drag = Drag::Paint;
        paintLastPos = -1;
        laneForEdit ("DRAW", false);
        mouseDrag (e);
        return;
    }
    if (tool == Tool::Line)
    {
        drag = Drag::Line;
        lineFromPos = pos; lineFromValue = val; lineTo = e.position;
        return;
    }
    const int i = pointNear (e.position);
    if (i >= 0)
    {
        drag = Drag::Point; dragPoint = selPoint = i;
        laneForEdit ("MOVE POINT", false);
        repaint();
        return;
    }
    // CURVES: drag a line up or down to bend it
    if (const auto* l = lane(); l != nullptr && l->shape == AutoShape::Curves && l->points.size() >= 2)
    {
        const double at = posAt (e.position.x);
        for (int k = 0; k + 1 < (int) l->points.size(); ++k)
            if (at > l->points[(size_t) k].pos && at < l->points[(size_t) k + 1].pos)
            {
                drag = Drag::Bend; dragPoint = k;
                lineFromValue = l->points[(size_t) k].curve;
                laneForEdit ("BEND", false);
                return;
            }
    }
    selPoint = -1;
    repaint();
}

void AutomationPanel::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::Resize)
    {
        if (onResize) onResize (resizeFrom - e.getDistanceFromDragStartY());
        return;
    }
    if (drag == Drag::None || selRow < 0 || block() < 0) return;
    auto& b = proc.song.blocks[(size_t) block()];
    const auto& tg = list[(size_t) selRow];
    auto* l = curLane (b, tg.target, tg.param);
    if (l == nullptr && drag != Drag::Line) return;
    const bool fine = e.mods.isShiftDown();
    if (drag == Drag::Point && l != nullptr && dragPoint >= 0 && dragPoint < (int) l->points.size())
    {
        double pos = fine || snap == Snap::Off ? posAt (e.position.x) : snapPos (posAt (e.position.x));
        const float lo = dragPoint > 0 ? l->points[(size_t) dragPoint - 1].pos : 0.0f;
        const float hi = dragPoint + 1 < (int) l->points.size() ? l->points[(size_t) dragPoint + 1].pos : (float) lines();
        pos = juce::jlimit ((double) lo, (double) hi, pos);
        const float v = valueAt (e.position.y);
        proc.withLock ([&] { l->points[(size_t) dragPoint].pos = (float) pos; l->points[(size_t) dragPoint].value = v; });
        readoutText = "LINE " + juce::String (pos, 2) + "  " + valueText (v);
        readoutAt = e.position;
    }
    else if (drag == Drag::Bend && l != nullptr && dragPoint >= 0 && dragPoint < (int) l->points.size())
    {
        const float c = juce::jlimit (-1.0f, 1.0f, lineFromValue - (float) e.getDistanceFromDragStartY() / std::max (1.0f, graph.getHeight() * 0.5f));
        proc.withLock ([&] { l->points[(size_t) dragPoint].curve = c; });
    }
    else if (drag == Drag::Paint && l != nullptr)
    {
        // paint: one point a line (a beat with SNAP: BEATS, a quarter-line with SNAP OFF), filling
        // in every one the mouse went past since the last move
        const double step = snap == Snap::Beats ? 4.0 : snap == Snap::Lines ? 1.0 : 0.25;
        const double raw = posAt (e.position.x);
        const double pos = std::round (raw / step) * step;
        const float v = valueAt (e.position.y);
        const double from = paintLastPos < 0 ? pos : paintLastPos;
        const float fromV = paintLastPos < 0 ? v : paintLastValue;
        proc.withLock ([&]
        {
            const int n = (int) std::lround (std::abs (pos - from) / step);
            for (int k = 0; k <= n; ++k)
            {
                const double q = n == 0 ? pos : from + (pos - from) * k / n;
                const float qv = n == 0 ? v : fromV + (v - fromV) * (float) k / (float) n;
                if (q < 0 || q > lines()) continue;
                bool found = false;
                for (auto& p : l->points) if (std::abs (p.pos - q) < 1e-4) { p.value = qv; found = true; }
                if (! found) l->points.push_back ({ (float) q, qv, 0.0f });
            }
            tidy (*l);
        });
        paintLastPos = pos; paintLastValue = v;
        readoutText = "LINE " + juce::String (pos, 2) + "  " + valueText (v);
        readoutAt = e.position;
    }
    else if (drag == Drag::Line) { lineTo = e.position; readoutText = valueText (valueAt (e.position.y)); readoutAt = e.position; }
    repaint();
}

void AutomationPanel::mouseUp (const juce::MouseEvent& e)
{
    if (drag == Drag::Line && selRow >= 0 && block() >= 0)
    {
        double a = lineFromPos, b = snapPos (posAt (e.position.x));
        float va = lineFromValue, vb = valueAt (e.position.y);
        if (b < a) { std::swap (a, b); std::swap (va, vb); }
        if (b - a > 1e-3)
        {
            auto& l = laneForEdit ("LINE", false);
            proc.withLock ([&]
            {
                l.points.erase (std::remove_if (l.points.begin(), l.points.end(), [a, b] (const AutoPoint& p) { return p.pos >= a - 1e-4 && p.pos <= b + 1e-4; }), l.points.end());
                l.points.push_back ({ (float) a, va, 0.0f });
                l.points.push_back ({ (float) b, vb, 0.0f });
                if (l.shape == AutoShape::Points) l.shape = AutoShape::Lines;
                tidy (l);
            });
        }
    }
    if (drag != Drag::None && drag != Drag::Resize) refresh();
    drag = Drag::None;
    readoutText.clear();
    repaint();
}

void AutomationPanel::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! graph.contains (e.position) || selRow < 0 || block() < 0 || tool != Tool::Edit) return;
    const int i = pointNear (e.position);
    if (i >= 0)
    {
        auto& l = laneForEdit ("REMOVE POINT", false);
        proc.withLock ([&] { l.points.erase (l.points.begin() + i); });
        selPoint = -1;
    }
    else
    {
        const double pos = snapPos (posAt (e.position.x));
        const float v = valueAt (e.position.y);
        auto& l = laneForEdit ("ADD POINT", false);
        proc.withLock ([&] { l.points.push_back ({ (float) pos, v, 0.0f }); tidy (l); });
        for (int k = 0; k < (int) l.points.size(); ++k) if (std::abs (l.points[(size_t) k].pos - pos) < 1e-4) selPoint = k;
        if (onStatus) onStatus ("POINT AT LINE " + juce::String (pos, 2) + ": " + valueText (v));
    }
    refresh();
}

bool AutomationPanel::keyPressed (const juce::KeyPress& k)
{
    if (k.isKeyCode (juce::KeyPress::deleteKey) && selPoint >= 0 && lane() != nullptr && selPoint < (int) lane()->points.size())
    {
        auto& l = laneForEdit ("REMOVE POINT", false);
        proc.withLock ([&] { l.points.erase (l.points.begin() + selPoint); });
        selPoint = -1;
        refresh();
        return true;
    }
    if (k.isKeyCode (juce::KeyPress::backspaceKey)) { if (query.isNotEmpty()) setQuery (query.dropLastCharacters (1)); return true; }
    if (k.isKeyCode (juce::KeyPress::escapeKey)) { if (query.isNotEmpty()) setQuery ({}); else if (auto* p = getParentComponent()) p->grabKeyboardFocus(); return true; }
    // (PB-010, Test Build 4) the list's own keys: Up / Down a row, Page Up / Down a page, Home / End; the graph follows the
    // selection and the list scrolls to it. They used to go on to the window, which gave them to the SEQUENCE list (or the
    // pattern). The other editing and navigation keys stop here too (Delete with no point picked, Left / Right, Tab, Insert),
    // so nothing outside AUTOMATION moves or changes; Return and the Cmd / Ctrl / Alt shortcuts still reach the window (Space
    // types into the search, as before)
    const auto m = k.getModifiers();
    if (! m.isCommandDown() && ! m.isCtrlDown() && ! m.isAltDown())
    {
        const int code = k.getKeyCode(), n = (int) list.size();
        const int page = juce::jmax (1, targetList.shownRows() - 1);
        int to = -2;
        if (code == juce::KeyPress::upKey)           to = selRow < 0 ? n - 1 : selRow - 1;
        else if (code == juce::KeyPress::downKey)    to = selRow < 0 ? 0 : selRow + 1;
        else if (code == juce::KeyPress::pageUpKey)  to = selRow - page;
        else if (code == juce::KeyPress::pageDownKey) to = selRow < 0 ? page - 1 : selRow + page;
        else if (code == juce::KeyPress::homeKey)    to = 0;
        else if (code == juce::KeyPress::endKey)     to = n - 1;
        if (to != -2)
        {
            if (n > 0)
            {
                to = juce::jlimit (0, n - 1, to);
                if (to != selRow) selectTarget (to);
                targetList.ensureVisible (to);
                repaint();
            }
            return true;
        }
        if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey
            || code == juce::KeyPress::tabKey || code == juce::KeyPress::insertKey)
            return true;
    }
    const auto c = k.getTextCharacter();
    if (c >= ' ' && c < 127 && ! k.getModifiers().isCommandDown()) { setQuery (query + juce::String::charToString (c)); return true; }
    return false;
}

// ---------------------------------------------------------------- drawing
void AutomationPanel::paint (juce::Graphics& g)
{
    const float px = Theme::px;
    const auto& P = Theme::palFor (*this);
    const juce::Colour accent = Theme::skin.accentMod;
    const bool modernPage = modern::appliesTo (*this);   // (Beta 2: MUTATOR / POLAR - the design system's type, never cut)
    const auto& T = modern::live();
    auto words = [&] (const juce::String& t, juce::Rectangle<float> a, juce::Colour c, juce::Justification j, bool mono = false)
    {
        if (modernPage) modern::paint::textFit (g, t, a, T, mono, c, j, px * 8.0f);
        else if (j == juce::Justification::centred) PixelFont::drawCentred (g, t, a, px, c);
        else PixelFont::drawLeft (g, t, a, px, c);
    };
    if (modernPage) modern::paint::window (g, getLocalBounds().toFloat(), T); else
    g.fillAll (P.panel);
    if (pol())
    {
        // (PW.7) the approved strip: a rule, its heading, the search box, the graph and a round handle on each point
        namespace Q = modern::polar; const auto dot = juce::String::fromUTF8 (" \xc2\xb7 "); const int b = block(), n = std::max (1, lines());
        g.fillAll (Q::col::of (0x1c232c)); g.setColour (Q::col::of (0x3c6879)); g.fillRect (0, 0, getWidth(), 1); g.setColour (Q::col::of (0x4f7f92)); g.fillRoundedRectangle ((float) getWidth() * 0.5f - T.s (17), 1.0f, T.s (34), T.s (3), T.s (1.5f));
        const auto track = juce::String (proc.song.trackNames[(size_t) juce::jlimit (0, kMaxTracks - 1, proc.editorState.track)]).toUpperCase();
        Q::pageTitle (g, header, T, "AUTOMATION" + dot + "BLOCK " + juce::String (b).paddedLeft ('0', 3), "TRACK " + juce::String (proc.editorState.track + 1) + (track.isEmpty() ? juce::String() : dot + track));
        Q::field (g, searchArea, T, hasKeyboardFocus (false)); g.setFont (T.label (Q::css (13)));
        auto small = [&] (const juce::String& t, juce::Rectangle<float> a, juce::Colour c, juce::Justification j) { g.setFont (T.label (Q::css (13))); g.setColour (c); g.drawText (t, a, j, true); };
        small (query.isEmpty() ? juce::String ("TYPE TO SEARCH") : query + (hasKeyboardFocus (false) ? "_" : ""), searchArea.reduced (T.s (8), 0), query.isEmpty() ? Q::col::of (0x8296a6) : T.text, juce::Justification::centredLeft);
        g.setColour (Q::col::graph); g.fillRoundedRectangle (graph, T.s (3));
        if (b < 0) return;
        const auto in = graph.reduced (px * 3); const int gl = PatternEditor::gridLines();
        for (int i = 0; i <= n; ++i)
        {
            const float x = std::round (toScreen (i, 0).x); const bool bar = i % std::max (16, gl) == 0, beat = i % gl == 0; if (! beat && in.getWidth() / (float) n < T.s (6)) continue;
            g.setColour (Q::col::of (bar ? 0x33475a : beat ? 0x263442 : 0x1a2530)); g.fillRect (x, graph.getY() + 1, 1.0f, graph.getHeight() - 2);
            if (bar && i < n) { g.setFont (T.mono (Q::css (11))); g.setColour (Q::col::of (0x8296a6)); g.drawText (juce::String::toHexString (i).toUpperCase().paddedLeft ('0', 2), juce::Rectangle<float> (x + T.s (4), graph.getY() + T.s (2), T.s (40), T.s (16)), juce::Justification::centredLeft); }
        }
        g.setColour (Q::col::of (0x263442)); g.fillRect (graph.getX() + 1, std::round (toScreen (0, 0.5f).y), graph.getWidth() - 2, 1.0f);
        g.setColour (Q::col::graphEdge); g.drawRoundedRectangle (graph.reduced (0.5f), T.s (3), 1.0f);
        const auto* la = lane(); const auto line = la != nullptr && la->bypass ? bypassedStar() : Q::col::of (0x5fcdf0);
        if (la == nullptr || la->points.empty()) small (selRow < 0 ? juce::String ("NOTHING TO AUTOMATE ON THIS TRACK") : juce::String ("DOUBLE-CLICK TO ADD A POINT, OR DRAW"), in, Q::col::soft, juce::Justification::centred);
        else
        {
            juce::Path path; const int steps = std::max (2, (int) in.getWidth() / 2);
            for (int i = 0; i <= steps; ++i) { const double pos = (double) i / steps * n; const auto pt = toScreen (pos, la->valueAt (pos)); if (i == 0) path.startNewSubPath (pt); else path.lineTo (pt); }
            g.setColour (line); g.strokePath (path, juce::PathStrokeType (std::max (1.5f, T.s (2)), juce::PathStrokeType::curved));
            for (int i = 0; i < (int) la->points.size(); ++i) { const auto pt = toScreen (la->points[(size_t) i].pos, la->points[(size_t) i].value); const float s = T.s (i == selPoint ? 11.0f : 8.0f); g.setColour (line); g.fillEllipse (pt.x - s * 0.5f, pt.y - s * 0.5f, s, s); if (i == selPoint) { g.setColour (juce::Colours::white); g.drawEllipse (pt.x - s * 0.5f, pt.y - s * 0.5f, s, s, std::max (1.0f, T.s (1.5f))); } }
            if (la->bypass) small ("BYPASSED - KEPT, NOT PLAYED (RIGHT-CLICK ITS NAME > ENABLE)", in.withHeight (T.s (20)), bypassedStar(), juce::Justification::centred);
        }
        if (drag == Drag::Line) { g.setColour (line.withAlpha (0.8f)); g.drawLine (juce::Line<float> (toScreen (lineFromPos, lineFromValue), lineTo), T.s (2)); }
        if (playPos >= 0) { g.setColour (juce::Colours::white); g.fillRect (toScreen (playPos, 0).x - 1.0f, graph.getY() + 1, 2.0f, graph.getHeight() - 2); }
        if (readoutText.isNotEmpty())
        {
            auto a = juce::Rectangle<float> (readoutAt.x + T.s (10), readoutAt.y - T.s (30), Q::wordsW (T, readoutText, 13) + T.s (18), T.s (25)).constrainedWithin (graph);
            Q::field (g, a, T, true); g.setFont (T.label (Q::css (13))); g.setColour (T.text); g.drawText (readoutText, a, juce::Justification::centred);
        }
        return;
    }
    // the grab strip along the top
    g.setColour (P.ink.withAlpha (0.35f));
    for (int i = 0; i < 3; ++i) g.fillRect ((float) getWidth() * 0.5f - px * 12, px * (1.5f + i * 1.5f), px * 24, px * 0.6f);
    const int blk = block();
    words ("TRACK " + juce::String (proc.editorState.track + 1) + "  BLOCK " + juce::String (blk).paddedLeft ('0', 3), header, modernPage ? T.accent : P.ink, juce::Justification::centredLeft);
    // search
    if (modernPage) modern::paint::well (g, searchArea, T, false, hasKeyboardFocus (false));
    else { g.setColour (P.paper); g.fillRect (searchArea); Theme::bevel (g, searchArea, false, std::max (1.0f, px * 0.5f), P); }
    words (query.isEmpty() ? juce::String ("TYPE TO SEARCH") : "SEARCH: " + query + (hasKeyboardFocus (false) ? "_" : ""),
           searchArea.reduced (px * 2, 0), query.isEmpty() ? (modernPage ? T.muted : P.ink.withAlpha (0.5f)) : (modernPage ? T.text : P.ink), juce::Justification::centredLeft);
    // the graph
    if (modernPage) modern::paint::well (g, graph, T, true);
    else { g.setColour (P.paper); g.fillRect (graph); Theme::bevel (g, graph, false, std::max (1.0f, px * 0.5f), P); }
    if (blk < 0) return;
    const int n = lines();
    const auto in = graph.reduced (px * 3);
    for (int l = 0; l <= n; ++l)
    {
        const float x = toScreen (l, 0).x;
        const int gl = PatternEditor::gridLines();
        const bool bar = l % std::max (16, gl) == 0, beat = l % gl == 0;   // (the pattern's GRID)
        if (! beat && in.getWidth() / n < px * 3) continue;
        g.setColour (P.ink.withAlpha (bar ? 0.45f : beat ? 0.25f : 0.1f));
        g.fillRect (x - (bar ? px * 0.5f : px * 0.25f), in.getY(), bar ? px : px * 0.5f, in.getHeight());
        if (bar && l < n) words (juce::String (l).paddedLeft ('0', 2), juce::Rectangle<float> (x + px * 2, in.getY(), px * 20, px * 9), modernPage ? T.muted : P.ink.withAlpha (0.6f), juce::Justification::centredLeft, true);
    }
    g.setColour (P.ink.withAlpha (0.2f));
    g.fillRect (in.getX(), toScreen (0, 0.5f).y, in.getWidth(), px * 0.5f);
    const auto* l = lane();
    if (l == nullptr || l->points.empty())
        words (selRow < 0 ? juce::String ("NOTHING TO AUTOMATE ON THIS TRACK") : juce::String ("DOUBLE-CLICK TO ADD A POINT, OR DRAW"), in.reduced (px * 4, 0), modernPage ? T.muted : P.ink.withAlpha (0.6f), juce::Justification::centred);
    if (l != nullptr && ! l->points.empty())
    {
        // the envelope, then its points
        juce::Path path;
        const int steps = (int) in.getWidth() / 2;
        for (int i = 0; i <= steps; ++i)
        {
            const double pos = (double) i / steps * n;
            const auto pt = toScreen (pos, l->valueAt (pos));
            if (i == 0) path.startNewSubPath (pt); else path.lineTo (pt);
        }
        g.setColour (l->bypass ? bypassedStar() : accent);
        g.strokePath (path, juce::PathStrokeType (px * 1.5f));
        if (l->bypass)
            words ("BYPASSED - KEPT, NOT PLAYED (RIGHT-CLICK ITS NAME > ENABLE)", in.reduced (px * 4, px * 2).withHeight (px * 10), bypassedStar(), juce::Justification::centredLeft);
        for (int i = 0; i < (int) l->points.size(); ++i)
        {
            const auto pt = toScreen (l->points[(size_t) i].pos, l->points[(size_t) i].value);
            const float s = px * (i == selPoint ? 5.0f : 3.5f);
            g.setColour (P.ink); g.fillRect (pt.x - s * 0.5f - px * 0.5f, pt.y - s * 0.5f - px * 0.5f, s + px, s + px);
            g.setColour (i == selPoint ? accent : P.paper); g.fillRect (pt.x - s * 0.5f + px * 0.5f, pt.y - s * 0.5f + px * 0.5f, s - px, s - px);
        }
    }
    if (drag == Drag::Line)
    {
        g.setColour (accent.withAlpha (0.8f));
        g.drawLine (juce::Line<float> (toScreen (lineFromPos, lineFromValue), lineTo), px * 1.5f);
    }
    // where the song is
    if (playPos >= 0)
    {
        const float x = toScreen (playPos, 0).x;
        g.setColour (P.ink); g.fillRect (x - px, in.getY(), px * 2, in.getHeight());
    }
    if (readoutText.isNotEmpty())
    {
        auto r = juce::Rectangle<float> (readoutAt.x + px * 6, readoutAt.y - px * 14, PixelFont::textWidth (readoutText, px) + px * 6, px * 11);
        r = r.constrainedWithin (graph);
        g.setColour (P.ink); g.fillRect (r);
        PixelFont::drawCentred (g, readoutText, r, px, P.paper);
    }
}

bool AutomationPanel::pol() const { return PixelFont::polar && modern::live().polar(); }

// (PW.7) the approved AUTOMATION strip: its heading and tools on one line; the control and the shape at the left, the envelope beside them
void AutomationPanel::layoutPolar()
{
    namespace P = modern::polar; const auto& T = modern::live(); const int s4 = T.si (4), kh = T.si (27);
    auto r = getLocalBounds().reduced (T.si (6), 0).withTrimmedBottom (T.si (6));
    auto top = r.removeFromTop (T.si (38)).withTrimmedTop (T.si (6)).withTrimmedBottom (T.si (5));
    auto put = [&] (PixButton& b) { const int w = P::keyW (T, b.getButtonText(), 12); b.setBounds (top.removeFromRight (std::min (w, top.getWidth()))); top.removeFromRight (s4); };
    put (hideBtn); top.removeFromRight (s4); put (onlyBtn); top.removeFromRight (s4); put (clearBtn); put (pasteBtn); put (copyBtn); top.removeFromRight (s4); put (snapBtn); top.removeFromRight (s4); put (lineBtn); put (drawBtn);
    header = top.toFloat();
    auto left = r.removeFromLeft (std::max (T.si (180), r.getWidth() * 24 / 100)); r.removeFromLeft (T.si (6));
    searchArea = left.removeFromTop (T.si (30)).toFloat(); left.removeFromTop (s4);
    P::shareKeys (left.removeFromBottom (kh), T, { &shapeBtn[0], &shapeBtn[1], &shapeBtn[2] }); left.removeFromBottom (s4);
    targetList.polarRowH = 27; targetList.setBounds (left); graph = r.toFloat();
}

void AutomationPanel::resized()
{
    hideBtn.setVisible (pol());
    if (pol()) { layoutPolar(); return; }
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    auto r = getLocalBounds();
    r.removeFromTop ((int) (kGrab * px));
    // left: what it is, the search, the controls, AUTOMATED ONLY
    auto left = r.removeFromLeft (std::min (charsW (30), (int) (r.getWidth() * 0.46f)));   // (v0.86: a little wider - names whole)
    r.removeFromLeft (gap * 2);
    header = left.removeFromTop (rowH).toFloat();
    left.removeFromTop (gap);
    searchArea = left.removeFromTop (rowH).toFloat();
    left.removeFromTop (gap);
    onlyBtn.setBounds (left.removeFromBottom (rowH));
    left.removeFromBottom (gap);
    targetList.setBounds (left);
    // right: the tools (in as many rows as they need), then the graph
    struct Item { juce::Component* c; int chars; int gapAfter; };
    const Item items[] = { { &shapeBtn[0], 6, 1 }, { &shapeBtn[1], 5, 1 }, { &shapeBtn[2], 6, 3 }, { &drawBtn, 4, 1 }, { &lineBtn, 4, 3 },
                           { &snapBtn, 11, 3 }, { &copyBtn, 4, 1 }, { &pasteBtn, 5, 1 }, { &clearBtn, 5, 0 } };
    auto row = r.removeFromTop (rowH);
    int x = row.getX();
    for (const auto& it : items)
    {
        const int w = charsW (it.chars);
        if (x + w > row.getRight() && x > row.getX())
        {
            r.removeFromTop (gap);
            row = r.removeFromTop (rowH);
            x = row.getX();
        }
        it.c->setBounds (x, row.getY(), w, rowH);
        x += w + gap * it.gapAfter;
    }
    r.removeFromTop (gap);
    graph = r.toFloat();
}
} // namespace prv::ui
