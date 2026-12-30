// Paula's Revenge - a plug-in instrument's page
#include "SynthPage.h"
#include "ChoppageProcessor.h"
#include "../project/ProjectAssets.h"
#include "../project/StorageLocations.h"
#include "modern/PolarPaint.h"
#include "ChoiceBox.h"
#include "LoadAsk.h"
#include "modern/ModernTheme.h"

namespace prv::ui
{
namespace { const char* kKnobLetters[kInstrumentKnobs] = { "L", "Q", "H", "W" }; }

// ---------------------------------------------------------------------------
// (v1.01 II) a plug-in docked in the page (CHOPPAGE): its name and two keys along the top, its own panel under them -
// as big as fits, never stretched
namespace
{
    class DockView : public juce::Component
    {
    public:
        PixButton pageBtn { "PLUG-IN PAGE..." }, closeBtn { "CLOSE" }, backBtn { "BACK" }, useBtn { "USE THE ONE FOUND" }, findBtn { "FIND IT..." };
        juce::String said;   // (NEW-079) a break that isn't there, or another file playing in its place: one amber line under the title, nothing at all otherwise
        juce::AudioProcessorEditor* editor = nullptr;
        juce::String title;
        DockView() { setOpaque (true); addAndMakeVisible (pageBtn); addAndMakeVisible (closeBtn); addAndMakeVisible (backBtn); addChildComponent (useBtn); addChildComponent (findBtn); }
        void setEditor (juce::AudioProcessorEditor* e)
        {
            if (e == editor) return;
            if (editor != nullptr) removeChildComponent (editor);
            editor = e;
            if (editor != nullptr) { addAndMakeVisible (editor); resized(); }
        }
        void paint (juce::Graphics& g) override
        {
            const auto& P = Theme::palFor (*this);
            g.fillAll (pc (0xff0b0f17));
            const float px = Theme::px;
            g.setColour (P.panel);
            g.fillRect (getLocalBounds().toFloat().withHeight (px * 13));
            PixelFont::drawLeft (g, title, getLocalBounds().toFloat().withHeight (px * 13).reduced (px * 2, 0), px, P.ink);
            if (said.isNotEmpty()) PixelFont::drawLeft (g, said, juce::Rectangle<float> (px * 2, px * 13, (float) (useBtn.isVisible() ? useBtn.getX() : findBtn.isVisible() ? findBtn.getX() : getWidth()) - px * 4, px * 13), px, pc (0xfff59e0b));
        }
        void resized() override
        {
            const float px = Theme::px;
            auto r = getLocalBounds();
            auto top = r.removeFromTop ((int) (px * 13)).reduced ((int) px);
            const auto cw = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
            closeBtn.setBounds (top.removeFromRight (cw (5))); top.removeFromRight ((int) px);
            backBtn.setBounds (top.removeFromRight (cw (4))); top.removeFromRight ((int) px);
            pageBtn.setBounds (top.removeFromRight (cw (15)));
            if (said.isNotEmpty())
            {
                auto row = r.removeFromTop ((int) (px * 13)).reduced ((int) px);
                if (findBtn.isVisible()) { findBtn.setBounds (row.removeFromRight (cw (10))); row.removeFromRight ((int) px); }
                if (useBtn.isVisible()) useBtn.setBounds (row.removeFromRight (cw (17)));
            }
            if (editor == nullptr) return;
            const int bw = std::max (1, editor->getWidth()), bh = std::max (1, editor->getHeight());
            r.reduce ((int) px, (int) px);
            const float sc = std::min ((float) r.getWidth() / (float) bw, (float) r.getHeight() / (float) bh);
            const float x = (float) r.getX() + ((float) r.getWidth() - (float) bw * sc) * 0.5f;
            const float y = (float) r.getY() + ((float) r.getHeight() - (float) bh * sc) * 0.5f;
            editor->setTopLeftPosition (0, 0);
            editor->setTransform (juce::AffineTransform::scale (sc).translated (x, y));
        }
    };
}


SynthPage::SynthPage (PaulaProcessor& p) : proc (p)
{
    getProperties().set ("prvModern", true);   // (Beta 2: drawn in the MUTATOR / POLAR design system under those skins)
    proc.pluginHost.onDockGone = [this] (juce::AudioPluginInstance& fx)
    {
        if (auto* dv = static_cast<DockView*> (dockView.get()); dv != nullptr && dv->editor != nullptr && dv->editor->getAudioProcessor() == &fx)
            dv->setEditor (nullptr);
    };
    fxRow.onOpen = [this] (int slot) { if (onOpenFx) onOpenFx (slot); };
    fxRow.onReplace = [this] (int slot) { if (onReplaceFx) onReplaceFx (slot); else if (onOpenFx) onOpenFx (slot); };   // (items 5 + 36)
    fxRow.onPresets = [this] (int slot) { if (onPresetsFx) onPresetsFx (slot); else if (onOpenFx) onOpenFx (slot); };
    fxRow.onOpenPage = [this] { if (onOpenEqFx) onOpenEqFx(); };
    shapeBtn.setClickingTogglesState (false);
    shapeBtn.onClick = [this] { if (onOpenShape) onOpenShape(); };
    addChildComponent (shapeBtn);
    fxRow.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    addAndMakeVisible (fxRow);
    utility.onChanged = [this] { if (onChanged) onChanged(); };
    utility.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    addChildComponent (utility);
    Theme::markDarkPage (*this);   // (dark with light text in the dark skin)
    setWantsKeyboardFocus (true);
    setOpaque (true);

    list.getNumRows = [this] { return (int) choices.size(); };
    list.getRowText = [this] (int r) { return PluginSearchBar::rowText (choices[(size_t) r]); };
    list.paintPolarRow = [this] (juce::Graphics& g, int r, juce::Rectangle<float> rr) { if (r >= 0 && r < (int) choices.size()) PluginSearchBar::polarRow (g, rr, choices[(size_t) r], r == list.selected); };
    list.onClick = [this] (int r, const juce::MouseEvent& e)
    {
        list.selected = r; list.repaint();
        if (e.mods.isPopupMenu() && r >= 0 && r < (int) choices.size())
        {
            juce::Component::SafePointer<SynthPage> safe (this);
            const auto d = choices[(size_t) r];
            showMenu (d.name.toUpperCase(), { { PluginSearchBar::isFavourite (d) ? "REMOVE FROM FAVOURITES" : "ADD TO FAVOURITES",
                                                [safe, d] { if (safe) { PluginSearchBar::toggleFavourite (d); safe->refreshList (true, prv::PluginHost::keyFor (d)); } } },
                                              { "LOAD IT", [safe, r] { if (safe) safe->choose (r); } } });
        }
    };
    search.onChanged = [this] { refreshList(); };
    search.selected = [this]() -> const juce::PluginDescription* { return list.selected >= 0 && list.selected < (int) choices.size() ? &choices[(size_t) list.selected] : nullptr; };
    addChildComponent (search);
    list.onDoubleClick = [this] (int r) { choose (r); };
    rescanBtn.onClick = [this] { proc.pluginHost.startScan(); };
    cancelBtn.onClick = [this] { if (inst().isPlugin()) setBrowsing (false); else if (onClose) onClose(); };

    windowBtn.onClick = [this] { openWindow(); };
    changeBtn.onClick = [this] { setBrowsing (true); };
    // (TB4 owner feedback, PG-025) POLAR: the plug-in's own editor in this page - the shared editor area, as on the FX page
    detachBtn.getProperties().set ("prvKind", (int) modern::KeyKind::Outline);   // (as the FX page's: an outlined action)
    detachBtn.setTooltip (PluginEditorArea::floatingOnly ? "THE PLUG-IN'S OWN EDITOR, IN ITS OWN WINDOW: OPENS IT, OR BRINGS IT TO THE FRONT. THE PLUG-IN KEEPS ITS SETTINGS" : "THE PLUG-IN'S OWN EDITOR IN ITS OWN WINDOW (DETACH) OR IN THIS PAGE (ATTACH) - THE PLUG-IN KEEPS ITS SETTINGS");
    detachBtn.onClick = [this] { setDetached (PluginEditorArea::floatingOnly ? true : ! editorArea.isDetached (proc.editorState.instrument)); };   // (M-9: OPEN)
    knobsBtn.setClickingTogglesState (false);
    knobsBtn.setTooltip ("ITS KNOBS L Q H W AND THE TRACK'S AUTO A / B - SHOWN HERE IN PLACE OF ITS EDITOR");
    knobsBtn.onClick = [this] { setKnobsOpen (! knobsShown); };
    addChildComponent (detachBtn);
    addChildComponent (knobsBtn);
    addChildComponent (editorArea);
    addChildComponent (paramList);
    paramList.onStatus = [this] (const juce::String& m) { if (onStatus) onStatus (m); };
    paramList.onOpenWindow = [this] { openWindow(); };
    paramList.onAutomate = [this] (int target, int param) { if (onAutomate) onAutomate (target, param); };
    expandBtn.setClickingTogglesState (false);
    expandBtn.setTooltip ("MORE ROOM FOR THE PLUG-IN'S EDITOR: THE ROWS UNDER IT FOLD AWAY (ON MOVES BESIDE THIS KEY) - AGAIN: THE PAGE AS IT WAS");
    expandBtn.onClick = [this] { setEditorExpanded (! expanded); };
    addChildComponent (expandBtn);
    editorArea.currentPlace = [this] { return editorPage() ? proc.editorState.instrument : -1; };
    editorArea.instanceAt = [this] (int i) -> juce::AudioPluginInstance*
    {
        if (i < 0 || i >= kMaxInstruments) return nullptr;
        const auto& in = proc.song.instruments[(size_t) i];
        if (! in.isPlugin() || in.isBuiltin() || in.isMidiOut() || in.isCvOut()) return nullptr;
        auto* sy = proc.synthAt (i);
        return sy != nullptr && ! PluginHost::docks (sy->instance()) ? &sy->instance() : nullptr;   // (CHOPPAGE: its own dock)
    };
    editorArea.titleFor = [this] (int i)
    {
        return "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + ": " + juce::String (proc.song.instruments[(size_t) i].pluginName);
    };
    editorArea.onStateChanged = [this]
    {
        detachBtn.setButtonText (PluginEditorArea::floatingOnly ? (editorArea.hasWindow (proc.editorState.instrument) ? "PLUG-IN WINDOW: IN FRONT" : "OPEN PLUG-IN WINDOW")
                                                                : editorArea.isDetached (proc.editorState.instrument) ? "ATTACH" : "DETACH");
        resized(); repaint();
    };
    // (Test Build 5 review, NEW-040 / NEW-041) an editor too big for the page tries the expanded view (EXPAND) before its window
    editorArea.canExpand = [this] { return ! expanded && editorPage(); };
    editorArea.expandPage = [this] (bool on) { setEditorExpanded (on); };
    instrBtn.onClick = [this]
    {
        // (PW.9, owner, 27 Dec 2026) only a way back: it was BACK TO A SAMPLE, which emptied the instrument. Nothing here touches it -
        // a synth goes only by LOAD, REPLACE or CLEAR, which ask, and undo brings it back
        if (knobsShown) setKnobsOpen (false);
        if (expanded) setEditorExpanded (false);
        openWindow();   // (a built-in synth: its panel; CHOPPAGE: its own; a VST3 / AU: its page, its window in front)
    };
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    backBtn.onClick = [this] { if (onBack) onBack(); else if (onClose) onClose(); };
    addAndMakeVisible (backBtn);

    outBox.labelChars = 7; outBox.valueChars = 6;
    outBox.format = [] (int v) { return v == 0 ? juce::String ("AUTO") : "TRACK " + juce::String (v); };
    outBox.onChange = [this] (int v)
    {
        proc.history.instrument (proc.editorState.instrument, "PLUG-IN OUTPUT", true);
        proc.withLock ([&] { inst().pluginOutput = v - 1; });
        repaint();
    };
    bendBox.labelChars = 5; bendBox.valueChars = 2;
    bendBox.onChange = [this] (int v)
    {
        proc.history.instrument (proc.editorState.instrument, "PITCH BEND RANGE", true);
        proc.withLock ([&] { inst().bendRange = v; });
    };
    trackBox.labelChars = 6; trackBox.valueChars = 1;
    trackBox.onChange = [this] (int) { repaint(); };

    for (int k = 0; k < kInstrumentKnobs; ++k)
    {
        learnK[k].onClick = [this, k] { learnKnob (k); };
        clearK[k].onClick = [this, k]
        {
            proc.history.instrument (proc.editorState.instrument, juce::String ("CLEAR KNOB ") + kKnobLetters[k]);
            proc.withLock ([&] { inst().knobs[k] = AutoTarget {}; });
            repaint();
        };
    }
    onBtn.onClick = [this] { toggleOn(); };
    chordsBtn.onClick = [this] { if (onChords) onChords(); };
    addChildComponent (chordsBtn);
    learnA.onClick = [this] { learnTrackKnob (0); };
    learnB.onClick = [this] { learnTrackKnob (1); };

    for (auto* c : std::initializer_list<juce::Component*> { &list, &rescanBtn, &cancelBtn, &windowBtn, &changeBtn, &instrBtn, &closeBtn,
                                                             &outBox, &bendBox, &trackBox, &learnA, &learnB, &onBtn })
        addChildComponent (c);
    for (int k = 0; k < kInstrumentKnobs; ++k) { addChildComponent (learnK[k]); addChildComponent (clearK[k]); }
}

SynthPage::~SynthPage()
{
    editorArea.stop();   // (its editor and the windows it opened go now, while this page is whole)
    if (auto* dv = static_cast<DockView*> (dockView.get())) dv->setEditor (nullptr);
    proc.pluginHost.onDockGone = nullptr;
    for (const auto& kv : heldKeys) { const int n = kv.second; proc.withLock ([&] { proc.player.jamNoteOff (n); }); }
}

Instrument& SynthPage::inst()
{
    return proc.song.instruments[(size_t) juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument)];
}

void SynthPage::opened (bool browse)
{
    shown = proc.editorState.instrument;
    showPluginPage = false;
    trackBox.setValue (proc.editorState.track + 1);
    learner.cancel();
    setBrowsing (browse || ! inst().isPlugin());
    grabKeyboardFocus();
}

void SynthPage::setBrowsing (bool b)
{
    browsing = b;
    learner.cancel();
    if (browsing)
    {
        refreshList();
        if (choices.empty() && ! proc.pluginHost.isScanning()) proc.pluginHost.startScan();
    }
    refresh();
}

void SynthPage::refreshList (bool keepPlace, const std::string& toggledKey)
{
    // (keep the highlighted one highlighted when the search or the favourites change)
    const std::string was = list.selected >= 0 && list.selected < (int) choices.size() ? prv::PluginHost::keyFor (choices[(size_t) list.selected]) : inst().pluginKey;
    // (Production Workflow item 35, PB-014) a favourite added or taken away: the list stays where it was - the same plug-in at the top
    // as before (the starred one moves up, the rest keep their place on screen); the search and the filter untouched
    // (anchored on the first plug-in shown that isn't the one starred - that one moves - so the screen keeps what it showed)
    const int top = list.scrollTop();
    std::string topKey; int topOff = 0;
    if (keepPlace)
        for (int i = std::max (0, top); i < (int) choices.size(); ++i)
            if (const auto k = prv::PluginHost::keyFor (choices[(size_t) i]); k != toggledKey) { topKey = k; topOff = i - top; break; }
    const auto all = proc.pluginHost.instruments();
    listedTotal = (int) all.size();
    choices = search.filter (all);
    list.selected = 0;
    for (int i = 0; i < (int) choices.size(); ++i)
        if (prv::PluginHost::keyFor (choices[(size_t) i]) == was) list.selected = i;
    if (keepPlace)
    {
        int newTop = std::min (top, std::max (0, (int) choices.size() - 1));
        for (int i = 0; i < (int) choices.size(); ++i)
            if (prv::PluginHost::keyFor (choices[(size_t) i]) == topKey) newTop = i - topOff;
        list.setScrollTop (newTop);
    }
    else list.ensureVisible (list.selected);
    list.repaint();
}

void SynthPage::choose (int row)
{
    if (row < 0 || row >= (int) choices.size()) return;
    const auto d = choices[(size_t) row];
    const int i = proc.editorState.instrument;
    auto made = std::make_shared<Instrument>();
    made->plugin = true;
    made->pluginKey = prv::PluginHost::keyFor (d);
    made->pluginName = d.name.toUpperCase().toStdString();
    made->name = made->pluginName.substr (0, 22);
    made->switchedOff = false;
    juce::Component::SafePointer<SynthPage> safe (this);
    auto loaded = [safe, i] (const juce::String& said)
    {
        if (safe == nullptr) return;
        auto& self = *safe;
        self.browsing = false;
        self.refresh();
        if (self.onChanged) self.onChanged();
        if (self.onStatus)
            self.onStatus (self.proc.pluginLoadedInstrument (i) ? (said.isNotEmpty() ? said : juce::String (self.inst().pluginName) + (self.editorPage() ? (PluginEditorArea::floatingOnly ? " LOADED - PLAY IT WITH THE KEYS; ITS EDITOR IS IN ITS OWN WINDOW, ITS PARAMETERS HERE"
                                                                                                                                                                         : " LOADED - PLAY IT WITH THE KEYS; ITS EDITOR IS ON THIS PAGE (DETACH: ITS OWN WINDOW)")
                                                                                                                                                     : " LOADED - PLAY IT WITH THE KEYS, OR OPEN ITS WINDOW"))
                                                                : juce::String (self.inst().pluginName) + ": " + self.proc.pluginHost.lastError (self.inst().pluginKey));
    };
    // (PW.4 C06) into an instrument that has a sound: KEEP SETTINGS & LOAD / CLEAR SETTINGS & LOAD / CANCEL; an empty one as always
    askLoadInto (inst(), i, "THE " + d.name,
        [safe, made, i, loaded] { if (safe == nullptr) return; juce::String said; safe->proc.replaceKeepingSettings (i, *made, said); loaded (said); },
        [safe, made, i, loaded, d] { if (safe == nullptr) return; safe->proc.loadClearingSettings (i, *made, "PLUG-IN INSTRUMENT " + d.name.toUpperCase() + " (SETTINGS CLEARED)"); loaded ({}); },
        [safe, i] { if (safe != nullptr && safe->onStatus) safe->onStatus ("NOTHING LOADED - INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + " AS IT WAS"); },
        [safe, made, i, loaded, d]
        {
            if (safe == nullptr) return;
            auto& self = *safe;
            self.proc.capturePluginStates();
            self.proc.history.instrument (i, "PLUG-IN INSTRUMENT " + d.name.toUpperCase());
            self.proc.withLock ([&] { std::swap (self.inst(), *made); });   // (an empty instrument: the plug-in in its place, as always)
            self.proc.updateMixerEffects();
            loaded ({});
        });
}

std::vector<float> SynthPage::readParams()
{
    if (auto* s = proc.synthAt (proc.editorState.instrument)) return prv::PluginHost::parameterValues (s->instance());
    return {};
}

void SynthPage::learnKnob (int k)
{
    if (! proc.pluginLoadedInstrument (proc.editorState.instrument)) { if (onStatus) onStatus ("THE PLUG-IN ISN'T LOADED"); return; }
    learner.arm (k, [this] { return readParams(); });
    openWindow();
    if (onStatus) onStatus (juce::String ("NOW MOVE A CONTROL IN THE PLUG-IN'S WINDOW FOR KNOB ") + kKnobLetters[k] + ", OR CLICK ON TO SWITCH IT ON/OFF (LEARN AGAIN STOPS)");
    repaint();
}

void SynthPage::learnTrackKnob (int k)
{
    if (! proc.pluginLoadedInstrument (proc.editorState.instrument)) { if (onStatus) onStatus ("THE PLUG-IN ISN'T LOADED"); return; }
    learner.arm (10 + k, [this] { return readParams(); });
    openWindow();
    if (onStatus) onStatus ("NOW MOVE A CONTROL IN THE PLUG-IN'S WINDOW FOR TRACK " + juce::String (trackBox.getValue()) + (k == 0 ? " AUTO A (V)" : " AUTO B (J)") + ", OR CLICK ON TO SWITCH IT ON/OFF");
    repaint();
}

bool SynthPage::dockShown() const { return dockView != nullptr && dockView->isVisible(); }

void SynthPage::updateDock()
{
    const int i = proc.editorState.instrument;
    auto* s = inst().isPlugin() && ! browsing && ! showPluginPage ? proc.synthAt (i) : nullptr;
    const bool dock = s != nullptr && PluginHost::docks (s->instance());
    if (! dock)
    {
        if (dockView != nullptr) { static_cast<DockView*> (dockView.get())->setEditor (nullptr); dockView->setVisible (false); }
        return;
    }
    if (dockView == nullptr)
    {
        auto d = std::make_unique<DockView>();
        d->closeBtn.onClick = [this] { if (onClose) onClose(); };
        d->backBtn.onClick = [this] { if (onBack) onBack(); else if (onClose) onClose(); };
        d->pageBtn.onClick = [this] { showPluginPage = true; updateDock(); };
        d->findBtn.onClick = [this] { if (onFindBreak && ! breaksAway.empty()) onFindBreak (breaksAway.front().path); };
        d->useBtn.onClick = [this] { if (breaksAway.empty() || breaksAway.front().found == juce::File()) return; const auto a0 = breaksAway.front(); if (a0.stands) keepBreak (a0.slot); else useBreak (a0.path, a0.found); };
        addChildComponent (*d);
        dockView = std::move (d);
    }
    auto* dv = static_cast<DockView*> (dockView.get());
    dv->title = "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + ": " + juce::String (inst().pluginName);
    dv->setBounds (getLocalBounds());
    dv->setEditor (proc.pluginHost.dockedEditor (s->instance()));
    dv->setVisible (true);
    dv->toFront (false);
    breaksSeen = 0; lookAtBreaks();
    dv->resized();
}

// (NEW-079) CHOPPAGE's breaks that aren't where the song says. Playback isn't touched: a missing one stays silent until USE or FIND
void SynthPage::lookAtBreaks()
{
    auto* s = proc.synthAt (proc.editorState.instrument); auto* c = s != nullptr ? dynamic_cast<ChoppageProcessor*> (&s->instance()) : nullptr; auto* dv = static_cast<DockView*> (dockView.get());
    if (c == nullptr || dv == nullptr) return;
    const auto v = c->session().version(); if (v == breaksSeen) return; breaksSeen = v;
    using St = bc::Session::Status; breaksAway.clear(); std::vector<Away> others; juce::String cant; auto named = [] (const std::string& p) { return juce::File::createFileWithoutCheckingPath (juce::String::fromUTF8 (p.c_str())); };
    for (int i = 0; i < bc::kSlots; ++i)
    {
        const auto& sl = c->session().slot (i); if (! sl.failedPath.empty() && cant.isEmpty()) cant = named (sl.failedPath).getFileName() + " CAN'T BE READ: NOT USED. ";
        Away a; a.slot = i; a.stands = sl.status == St::ready && ! sl.standsFor.empty(); if (! a.stands && sl.status != St::missing && sl.status != St::unreadable) continue;
        a.path = prv::assetPathInSong ("break:", juce::String::fromUTF8 ((a.stands ? sl.standsFor : sl.file).c_str())); if (a.stands) { a.found = named (sl.file); others.push_back (a); continue; }
        const auto name = juce::File::createFileWithoutCheckingPath (a.path).getFileName();
        const juce::File song = juce::File::isAbsolutePath (proc.editorState.currentFile) ? juce::File (proc.editorState.currentFile).getParentDirectory() : juce::File();
        for (const auto& d : { song, c->getBrowserFolder(), prv::storage::folder (prv::storage::Place::Samples) }) if (d != juce::File() && d.getChildFile (name).existsAsFile() && d.getChildFile (name).getFullPathName() != a.path) { a.found = d.getChildFile (name); break; }
        breaksAway.push_back (a);
    }
    const auto more = (int) breaksAway.size() + (int) others.size() - 1; breaksAway.insert (breaksAway.end(), others.begin(), others.end());   // (the silent ones first)
    juce::String t;
    if (! breaksAway.empty())
    {
        const auto& a = breaksAway.front(); const auto name = juce::File::createFileWithoutCheckingPath (a.path).getFileName(); const bool unread = c->session().slot (a.slot).status == St::unreadable; const auto rest = more > 0 ? " (AND " + juce::String (more) + " MORE)" : juce::String();
        t = cant + (a.stands ? "BREAK " + juce::String (a.slot + 1) + ": THE SONG'S " + name + " ISN'T THERE - ANOTHER FILE OF THAT NAME PLAYS, FROM " + a.found.getParentDirectory().getFileName() + rest
                             : "BREAK " + juce::String (a.slot + 1) + ", " + name + (unread ? ", CAN'T BE READ" : ", ISN'T FOUND") + ": SILENT, ITS CHOPS ARE KEPT" + rest + (a.found != juce::File() ? " - ONE OF THAT NAME IS IN " + a.found.getParentDirectory().getFileName() : juce::String()));
    }
    const bool any = ! breaksAway.empty(), stands = any && breaksAway.front().stands; dv->findBtn.setVisible (any); dv->useBtn.setVisible (any && breaksAway.front().found != juce::File()); dv->useBtn.setButtonText (stands ? "KEEP THIS ONE" : "USE THE ONE FOUND");
    dv->findBtn.setTooltip (any ? "THE SONG LEFT IT AT " + breaksAway.front().path : juce::String()); dv->useBtn.setTooltip (dv->useBtn.isVisible() ? breaksAway.front().found.getFullPathName() + (stands ? " - THE SONG KEEPS THIS FILE FROM NOW ON" : " - ONLY ITS NAME IS THE SAME FOR CERTAIN: LISTEN BEFORE YOU SAVE") : juce::String());
    if (t != dv->said) { dv->said = t; dv->resized(); dv->repaint(); }
}

void SynthPage::useBreak (const juce::String& path, const juce::File& f)
{
    auto* s = proc.synthAt (proc.editorState.instrument); auto* c = s != nullptr ? dynamic_cast<ChoppageProcessor*> (&s->instance()) : nullptr; if (c == nullptr) return;
    using St = bc::Session::Status; int n = 0; auto& ses = c->session();
    for (int i = 0; i < bc::kSlots; ++i)
    {
        const auto& sl = ses.slot (i); const bool stands = sl.status == St::ready && ! sl.standsFor.empty(); if (! stands && sl.status != St::missing && sl.status != St::unreadable) continue;
        if (prv::assetPathInSong ("break:", juce::String::fromUTF8 ((stands ? sl.standsFor : sl.file).c_str())) != path) continue;
        if (stands || ! sl.unread.empty()) ses.relink (i, f.getFullPathName().toStdString()); else ses.loadFile (i, f.getFullPathName().toStdString()); ++n;
    }
    if (n > 0 && onStatus) onStatus (f.getFileName() + " IS USED, WITH THE SONG'S OWN CHOPS - SAVE KEEPS IT");
}

juce::String SynthPage::breakLine() const { return dockView != nullptr ? static_cast<DockView*> (dockView.get())->said : juce::String(); }
void SynthPage::keepBreak (int slot)
{
    auto* s = proc.synthAt (proc.editorState.instrument); auto* c = s != nullptr ? dynamic_cast<ChoppageProcessor*> (&s->instance()) : nullptr; if (c == nullptr) return;
    c->session().acceptStandIn (slot); lookAtBreaks(); if (onStatus) onStatus ("KEPT: IT IS THE SONG'S OWN BREAK FROM NOW ON - SAVE KEEPS IT");
}

bool SynthPage::dockedUndoKey (const juce::KeyPress& k)
{
    auto* dv = static_cast<DockView*> (dockView.get());
    if (dv == nullptr || ! dv->isVisible() || dv->editor == nullptr || ! isVisible()) return false;
    return dv->editor->keyPressed (k);
}

void SynthPage::openWindow()
{
    const int i = proc.editorState.instrument;
    if (inst().isBuiltin()) { if (onOpenBuiltin) onOpenBuiltin(); return; }
    if (auto* s = proc.synthAt (i); s != nullptr && PluginHost::docks (s->instance())) { showPluginPage = false; updateDock(); return; }
    if (editorPage() && editorArea.instanceAt && editorArea.instanceAt (i) != nullptr)
    {
        // (POLAR) its editor shown: in this page, or - if it is detached, or the page shows its KNOBS AND AUTO rows (LEARN),
        // or isn't on the screen - in its own window
        if (editorArea.isDetached (i) || knobsShown || ! editorArea.isShowing()) editorArea.setDetached (i, true);
        else editorArea.refresh();
        refresh();
        return;
    }
    if (auto* s = proc.synthAt (i))
        proc.pluginHost.openEditor (s->instance(), "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + ": " + juce::String (inst().pluginName));
    else if (onStatus) onStatus ("THE PLUG-IN ISN'T LOADED: " + proc.pluginHost.lastError (inst().pluginKey));
}

void SynthPage::refresh()
{
    updateDock();
    fxRow.refresh();
    const bool plug = inst().isPlugin() && ! browsing;
    fxRow.setVisible (! browsing && ! inst().isMidiOut());
    utility.setVisible (! browsing && ! inst().isMidiOut() && ! inst().isCvOut());
    utility.refresh();
    shapeBtn.setVisible (plug && ! inst().isMidiOut() && ! inst().isCvOut());
    shapeBtn.setToggleState (inst().shapesSynth(), juce::dontSendNotification);
    list.setVisible (browsing);
    search.setVisible (browsing);
    rescanBtn.setVisible (browsing);
    cancelBtn.setVisible (browsing);
    for (auto* c : std::initializer_list<juce::Component*> { &windowBtn, &changeBtn, &instrBtn, &outBox, &bendBox, &trackBox, &learnA, &learnB, &onBtn, &chordsBtn })
        c->setVisible (plug);
    for (int k = 0; k < kInstrumentKnobs; ++k) { learnK[k].setVisible (plug); clearK[k].setVisible (plug); }
    // (TB4 owner feedback, PG-025) POLAR: DETACH / ATTACH in place of OPEN PLUG-IN WINDOW; KNOBS AND AUTO folds its rows
    const bool ep = editorPage();
    const bool rows = plug && (! ep || knobsShown);
    if (ep)
    {
        windowBtn.setVisible (false);
        for (int k = 0; k < kInstrumentKnobs; ++k) { learnK[k].setVisible (rows); clearK[k].setVisible (rows); }
        for (auto* c : std::initializer_list<juce::Component*> { &trackBox, &learnA, &learnB }) c->setVisible (rows);
    }
    const bool loadedHere = ep && proc.pluginLoadedInstrument (proc.editorState.instrument);
    detachBtn.setVisible (loadedHere);
    detachBtn.setButtonText (PluginEditorArea::floatingOnly ? (editorArea.hasWindow (proc.editorState.instrument) ? "PLUG-IN WINDOW: IN FRONT" : "OPEN PLUG-IN WINDOW")
                                                            : editorArea.isDetached (proc.editorState.instrument) ? "ATTACH" : "DETACH");
    knobsBtn.setVisible (ep);
    expandBtn.setVisible (ep && ! PluginEditorArea::floatingOnly);   // (M-9: no EXPAND)
    expandBtn.setToggleState (expanded, juce::dontSendNotification);
    if (expandedNow())
        for (auto* c : std::initializer_list<juce::Component*> { &outBox, &bendBox, &shapeBtn, &utility, &fxRow, &instrBtn, &chordsBtn })
            c->setVisible (false);   // (folded away; ON stays, in the key row)
    knobsBtn.setToggleState (knobsShown, juce::dontSendNotification);
    knobsBtn.setButtonText (knobsShown ? "KNOBS AND AUTO: HIDE" : "KNOBS AND AUTO");
    editorArea.setVisible (ep && ! knobsShown);
    paramList.setVisible (ep && ! knobsShown && PluginEditorArea::floatingOnly && loadedHere);   // (MOD-V4 C)
    if (paramList.isVisible()) paramList.setTarget (kAutoInstrumentBase + proc.editorState.instrument);
    closeBtn.setVisible (true);
    if (plug)
    {
        outBox.setValue (inst().pluginOutput + 1);
        bendBox.setValue (inst().bendRange);
        const bool on = proc.player.instrumentIsOn (proc.editorState.instrument);
        onBtn.setToggleState (on, juce::dontSendNotification);
        onBtn.setButtonText (on ? "ON" : "OFF");
        const bool loaded = proc.pluginLoadedInstrument (proc.editorState.instrument);
        windowBtn.setEnabled (loaded);
        windowBtn.setButtonText (inst().isBuiltin() ? "OPEN " + juce::String (inst().pluginName) + " PAGE" : juce::String ("OPEN PLUG-IN WINDOW"));
        for (auto& b : learnK) b.setEnabled (loaded);
        learnA.setEnabled (loaded); learnB.setEnabled (loaded);
        for (int k = 0; k < kInstrumentKnobs; ++k) learnK[k].setToggleState (learner.armed && learner.what == k, juce::dontSendNotification);
        learnA.setToggleState (learner.armed && learner.what == 10, juce::dontSendNotification);
        learnB.setToggleState (learner.armed && learner.what == 11, juce::dontSendNotification);
    }
    resized();
    editorArea.refresh();   // (the instrument shown, or its plug-in, may have changed: its editor follows at once)
    repaint();
}

bool SynthPage::editorPage() const
{
    if (! embedEditor || browsing) return false;
    const auto& in = proc.song.instruments[(size_t) proc.editorState.instrument];
    return in.isPlugin() && ! in.isBuiltin() && ! in.isMidiOut() && ! in.isCvOut() && in.pluginKey != kChoppageKey;
}

void SynthPage::setEmbeddedEditor (bool on)
{
    if (on == embedEditor) return;
    embedEditor = on;
    if (! on) knobsShown = false;
    refresh();
}

void SynthPage::setDetached (bool detach)
{
    const int i = proc.editorState.instrument;
    if (! editorPage() || ! proc.pluginLoadedInstrument (i)) return;
    if (! detach && knobsShown) knobsShown = false;   // (ATTACH: the editor in the page, so the rows fold away)
    editorArea.setDetached (i, detach);
    refresh();
}

void SynthPage::setEditorExpanded (bool on)
{
    if (on == expanded) return;
    expanded = on;
    refresh();
}

void SynthPage::setKnobsOpen (bool open)
{
    if (open == knobsShown) return;
    knobsShown = open;
    if (! open) learner.cancel();
    refresh();
}

void SynthPage::tick()
{
    if (utility.isVisible()) utility.tickMods();   // (PW.6)
    if (! dockShown() && ! showPluginPage && ! browsing && inst().isPlugin() && inst().pluginKey == kChoppageKey) updateDock();
    if (dockShown() && static_cast<DockView*> (dockView.get())->editor == nullptr) updateDock();   // (CHOPPAGE made again - a file found in a project, an UNDO: its panel comes back)
    if (dockShown()) lookAtBreaks();
    if (proc.editorState.instrument != shown)
    {
        shown = proc.editorState.instrument;
        showPluginPage = false;
        learner.cancel();
        if (! inst().isPlugin() && ! browsing) { if (onClose) onClose(); return; }
        refresh();
    }
    if (browsing)
    {
        const auto s = proc.pluginHost.scanStatus();
        if (s != lastScan) { lastScan = s; repaint(); }
        if ((int) proc.pluginHost.instruments().size() != listedTotal) refreshList();
    }
    // the ON button follows V / J switching while the song plays
    if (! browsing && inst().isPlugin() && onBtn.getToggleState() != proc.player.instrumentIsOn (proc.editorState.instrument)) refresh();
    // LEARN: the first control that moves
    const int moved = learner.poll();
    if (moved >= 0) learned (moved);
}

void SynthPage::learned (int param)
{
    const int i = proc.editorState.instrument;
    auto* s = proc.synthAt (i);
    const juce::String name = juce::String (inst().pluginName) + ": "
                            + (param == kAutoOnOff ? juce::String ("ON/OFF")
                               : s ? prv::PluginHost::parameterName (s->instance(), param) : juce::String ("#") + juce::String (param));
    const juce::String how = param == kAutoOnOff ? " (00 = OFF, 01-FF = ON)" : "";
    const AutoTarget t { kAutoInstrumentBase + i, param, name.toStdString() };
    if (learner.what < 10)
    {
        const int k = learner.what;
        proc.history.instrument (i, juce::String ("KNOB ") + kKnobLetters[k] + " = " + name);
        proc.withLock ([&] { inst().knobs[k] = t; });
        if (onStatus) onStatus (juce::String ("KNOB ") + kKnobLetters[k] + " NOW MOVES " + name + " - USE " + kKnobLetters[k] + "XX ON THIS INSTRUMENT'S NOTES" + how);
    }
    else
    {
        const int k = learner.what - 10, tr = trackBox.getValue() - 1;
        proc.history.mixer ("TRACK " + juce::String (tr + 1) + (k == 0 ? " AUTO A = " : " AUTO B = ") + name);
        proc.withLock ([&] { proc.song.mixer.trackAuto[tr][k] = t; });
        if (onStatus) onStatus ("TRACK " + juce::String (tr + 1) + (k == 0 ? " AUTO A (VXX) NOW MOVES " : " AUTO B (JXX) NOW MOVES ") + name + how);
    }
    learner.cancel();
    refresh();
}

void SynthPage::toggleOn()
{
    // with LEARN armed, ON is learned: the knob then switches the instrument on and off
    if (learner.armed) { learned (kAutoOnOff); return; }
    const int i = proc.editorState.instrument;
    const bool off = ! inst().switchedOff;
    proc.history.instrument (i, off ? "INSTRUMENT OFF" : "INSTRUMENT ON");
    proc.withLock ([&] { inst().switchedOff = off; proc.player.setInstrumentOn (i, -1); });   // (the button wins over V / J switching)
    if (onStatus) onStatus (off ? "INSTRUMENT SWITCHED OFF - ITS NOTES ARE SILENT" : "INSTRUMENT SWITCHED ON");
    refresh();
}

bool SynthPage::keyPressed (const juce::KeyPress& k)
{
    if (k.getKeyCode() == juce::KeyPress::escapeKey)
    {
        if (browsing && search.query.isNotEmpty()) { search.setQuery ({}); return true; }
        if (learner.armed) { learner.cancel(); refresh(); return true; }
        if (paramList.cancelLearn()) return true;   // (R03: Esc: LEARN off, the page stays)
        if (browsing && inst().isPlugin()) { setBrowsing (false); return true; }
        if (onClose) onClose();
        return true;
    }
    if (k.getModifiers().isCommandDown() || k.getModifiers().isCtrlDown()) return false;
    if (browsing)
    {
        if (search.keyPressed (k)) return true;   // (typing searches)
        const int code = k.getKeyCode();
        if (code == juce::KeyPress::returnKey) { choose (list.selected); return true; }
        if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
        {
            list.selected = juce::jlimit (0, std::max (0, (int) choices.size() - 1), list.selected + (code == juce::KeyPress::upKey ? -1 : 1));
            list.ensureVisible (list.selected);
            return true;
        }
    }
    // the computer keyboard plays the instrument
    static const char* lower = "zsxdcvgbhnjm,l.;/";
    static const char* upper = "q2w3er5t6y7ui9o0p";
    const auto ch = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    int note = -1;
    for (int i = 0; lower[i]; ++i) if (ch == (juce::juce_wchar) lower[i]) note = proc.editorState.octave * 12 + i + 1;
    for (int i = 0; upper[i]; ++i) if (ch == (juce::juce_wchar) upper[i]) note = (proc.editorState.octave + 1) * 12 + i + 1;
    if (note <= 0) return false;
    note = juce::jlimit (1, (int) kNoteMax, note);
    if (heldKeys.count (k.getKeyCode()) == 0)
    {
        heldKeys[k.getKeyCode()] = note;
        proc.withLock ([&] { proc.player.jamNoteOn (note, proc.editorState.instrument); });
        proc.keyNoteInput (note, true);   // (CAPTURE hears it)
    }
    return true;
}

bool SynthPage::keyStateChanged (bool)
{
    for (auto it = heldKeys.begin(); it != heldKeys.end();)
    {
        if (! juce::KeyPress::isKeyCurrentlyDown (it->first))
        {
            const int n = it->second;
            proc.withLock ([&] { proc.player.jamNoteOff (n); });
            proc.keyNoteInput (n, false);   // (CAPTURE hears it)
            it = heldKeys.erase (it);
        }
        else ++it;
    }
    return false;
}

void SynthPage::paint (juce::Graphics& g)
{
    const float px = Theme::px;
    if (polarPage())
    {
        // (PW.7) the approved AU/VST page: its heading, the dials' module (the list draws it), and one line of the instrument's own settings
        namespace P = modern::polar; const auto& T = modern::live(); const auto& in = inst(); const int i = proc.editorState.instrument;
        g.fillAll (T.window);
        const auto dot = juce::String::fromUTF8 (" \xc2\xb7 "), dash = juce::String::fromUTF8 (" \xe2\x80\x94 ");
        juce::PluginDescription d; const bool known = proc.pluginHost.findDescription (in.pluginKey, d), loaded = proc.pluginLoadedInstrument (i);
        const auto where = in.isBuiltin() ? juce::String ("BUILT-IN SYNTH: OUTPUT AND KNOBS") : loaded ? (known ? (d.pluginFormatName == "AudioUnit" ? juce::String ("AU") : d.pluginFormatName.toUpperCase()) + " BY " + d.manufacturerName.toUpperCase() + dot : juce::String())
                               + (proc.player.instrumentIsOn (i) ? "PLAYS INTO TRACK " + juce::String (proc.player.synthOutputTrack (i) + 1) + (in.pluginOutput < 0 ? " (AUTO)" : "") : juce::String ("SWITCHED OFF"))
                               : proc.pluginHost.lastError (in.pluginKey) == "LOADING..." ? juce::String ("LOADING: IT PLAYS AS SOON AS IT IS IN") : "MISSING: " + proc.pluginHost.lastError (in.pluginKey) + " (SILENT, SETTINGS KEPT)";
        P::pageTitle (g, titleArea, T, "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + dot + (browsing ? juce::String ("PICK A PLUG-IN") : juce::String (in.name.empty() ? in.pluginName : in.name).toUpperCase() + dash + (in.isBuiltin() ? "OUTPUT" : "AU/VST")), browsing ? juce::String() : where);
        auto say = [&] (const juce::String& t, juce::Rectangle<float> a, juce::Colour c) { g.setFont (T.label (P::css (12))); g.setColour (c); g.drawText (t, a, juce::Justification::centredLeft, true); };
        if (browsing)
        {
            const bool narrowed = search.query.isNotEmpty() || search.favouritesOnly;
            PluginSearchBar::polarListBox (g, list.getBounds().toFloat(), "PLUG-IN INSTRUMENTS");
            say (proc.pluginHost.isScanning() ? proc.pluginHost.scanStatus() : juce::String ((int) choices.size()) + (narrowed ? " FOUND" : " INSTRUMENTS") + dot + "RIGHT-CLICK TO STAR", infoArea, P::col::soft);
            return;
        }
        if (! polarBox.isEmpty()) P::module (g, polarBox, T);
        if (utility.isVisible() && ! utilLabel.isEmpty()) say ("UTILITY", utilLabel, P::col::soft);
        if (shapeBtn.isVisible())
        {
            juce::String t; if (in.volEnv.on) t << "VOL ENV";
            if (in.filter != FilterType::Off) t << (t.isEmpty() ? "" : " + ") << (in.filter == FilterType::LowPass ? "LOW" : in.filter == FilterType::HighPass ? "HIGH" : "BAND") << " " << (in.cutoff < 1000.0f ? juce::String (juce::roundToInt (in.cutoff)) + "HZ" : juce::String (in.cutoff / 1000.0f, 1) + "K");
            say (t.isEmpty() ? juce::String ("OFF") : t, shapeInfo, in.shapesSynth() ? T.text : P::col::soft);
        }
        if (trackArea.isEmpty()) return;
        for (int k = 0; k < kInstrumentKnobs; ++k) { const auto& t = in.knobs[k]; say (juce::String ("KNOB ") + kKnobLetters[k] + "XX: " + (t.param >= 0 ? juce::String (t.name) : juce::String ("NOT SET")), knobArea[k], t.param >= 0 ? T.text : P::col::soft); }
        const int tr = trackBox.getValue() - 1; const auto &a = proc.song.mixer.trackAuto[tr][0], &b = proc.song.mixer.trackAuto[tr][1];
        say ("TRACK " + juce::String (tr + 1) + ":  A = " + (a.valid() ? juce::String (a.name) : juce::String ("-")) + "   B = " + (b.valid() ? juce::String (b.name) : juce::String ("-")), trackArea, T.text);
        return;
    }
    if (embedEditor && modern::appliesTo (*this) && modern::live().polar())
    {
        // (TB4 owner feedback, PG-025) POLAR: the page a module of its own and the plug-in's editor in a recessed panel,
        // as on the FX page
        const auto& T = modern::live();
        modern::paint::window (g, getLocalBounds().toFloat(), T);
        modern::paint::plate (g, getLocalBounds().toFloat().reduced (T.s (2)), T);
        if (editorArea.isVisible() && ! editorArea.getBounds().isEmpty()) modern::paint::well (g, editorArea.getBounds().toFloat(), T, true);
    }
    else g.fillAll (Theme::palFor (*this).panel);
    const int i = proc.editorState.instrument;
    const juce::String title = "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2)
                             + (browsing ? juce::String (": PICK A VST3 / AU INSTRUMENT") : inst().isBuiltin() ? juce::String (": BUILT-IN SYNTH - OUTPUT AND KNOBS") : juce::String (": PLUG-IN INSTRUMENT"));
    auto fit = [px] (juce::String t, float w) { const int n = std::max (4, (int) (w / (px * PixelFont::kCellW))); return t.length() > n ? t.substring (0, n - 2) + ".." : t; };
    PixelFont::drawLeft (g, PixelFont::textWidth (title, px) > titleArea.getWidth()
                              ? "INSTRUMENT " + juce::String::toHexString (i + 1).toUpperCase().paddedLeft ('0', 2) + (browsing ? ": PICK A PLUG-IN" : "")   // (POLAR: EXPAND shares the row)
                              : title,
                         titleArea, px, Theme::palFor (*this).ink);
    if (utility.isVisible()) PixelFont::drawLeft (g, "UTILITY", utilLabel, px, Theme::palFor (*this).ink);
    if (shapeBtn.isVisible())
    {
        // what the filter and envelopes are doing to it
        const auto& in = inst();
        juce::String t;
        if (in.volEnv.on) t << "VOL ENV";
        if (in.filter != FilterType::Off)
            t << (t.isEmpty() ? "" : " + ") << (in.filter == FilterType::LowPass ? "LOW" : in.filter == FilterType::HighPass ? "HIGH" : "BAND") << " "
              << (in.cutoff < 1000.0f ? juce::String (juce::roundToInt (in.cutoff)) + "HZ" : juce::String (in.cutoff / 1000.0f, 1) + "K");
        if (t.isEmpty()) t = "OFF";
        const int n = (int) (shapeInfo.getWidth() / (px * PixelFont::kCellW));
        if (t.length() > n) t = t.substring (0, std::max (2, n - 2)) + "..";
        PixelFont::drawLeft (g, t, shapeInfo, px, in.shapesSynth() ? Theme::palFor (*this).ink : Theme::palFor (*this).faint);
    }

    if (browsing)
    {
        const auto s = proc.pluginHost.scanStatus();
        const bool narrowed = search.query.isNotEmpty() || search.favouritesOnly;
        const juce::String t = proc.pluginHost.isScanning() ? s : juce::String ((int) choices.size()) + (narrowed ? " FOUND" : " INSTRUMENTS")
                                                                  + " - RIGHT-CLICK TO STAR";
        PixelFont::drawLeft (g, fit (t, infoArea.getWidth()), infoArea, px, Theme::palFor (*this).ink);
        return;
    }
    const auto& in = inst();
    juce::PluginDescription d;
    const bool known = proc.pluginHost.findDescription (in.pluginKey, d);
    const bool loaded = proc.pluginLoadedInstrument (i);
    juce::StringArray lines;
    lines.add (juce::String (in.pluginName) + (known ? "  BY " + d.manufacturerName.toUpperCase() + " (" + (d.pluginFormatName == "AudioUnit" ? juce::String ("AU") : d.pluginFormatName.toUpperCase()) + ")" : juce::String()));
    lines.add (loaded && ! proc.player.instrumentIsOn (i) ? juce::String ("SWITCHED OFF: SILENT UNTIL IT IS ON AGAIN") :
               loaded ? "PLAYS INTO TRACK " + juce::String (proc.player.synthOutputTrack (i) + 1) + "'S MIXER STRIP" + (in.pluginOutput < 0 ? " (AUTO)" : "")
                      : proc.pluginHost.lastError (in.pluginKey) == "LOADING..." ? juce::String ("LOADING IN THE BACKGROUND - IT PLAYS AS SOON AS IT IS IN; SETTINGS KEPT")   // (NEW-039)
                      : "MISSING: " + proc.pluginHost.lastError (in.pluginKey) + " - SILENT, SETTINGS KEPT");
    auto r = infoArea;
    if (infoBeside && ! infoArea.isEmpty())   // (PW.6: one line, beside the title)
        modern::paint::text (g, lines.joinIntoString ("   "), infoArea, modern::live().label (px * 6.0f / modern::live().scale), modern::live().text.withAlpha (0.8f), juce::Justification::centredLeft);
    else if (! infoArea.isEmpty())   // (folded in the expanded view)
        for (auto& l : lines) { auto row = r.removeFromTop (px * 11); PixelFont::drawLeft (g, fit (l, row.getWidth()), row, px, Theme::palFor (*this).ink); }

    if (! editorNote.isEmpty() && editorArea.editor() == nullptr && loaded)
    {
        // (POLAR, PG-025) where its editor is when it isn't in this page
        const int pl = proc.editorState.instrument;
        const bool big = editorArea.tooBig();
        const juce::String t = editorArea.isDetached (pl) ? (big ? juce::String ("IN ITS OWN WINDOW: ITS EDITOR IS BIGGER THAN THIS PAGE")
                                                                 : juce::String ("IN ITS OWN WINDOW - ATTACH BRINGS IT BACK HERE"))
                             : big ? juce::String ("ITS EDITOR IS BIGGER THAN THIS PAGE - DETACH SHOWS IT IN ITS OWN WINDOW") : juce::String();
        if (t.isNotEmpty()) PixelFont::drawLeft (g, fit (t, editorNote.getWidth()), editorNote.withHeight (px * 11), px, Theme::palFor (*this).ink);
    }
    if (trackArea.isEmpty()) return;   // (POLAR: the KNOBS AND AUTO rows folded away for its editor)
    for (int k = 0; k < kInstrumentKnobs; ++k)
    {
        const auto& t = in.knobs[k];
        const juce::String txt = juce::String ("KNOB ") + kKnobLetters[k] + "XX: " + (t.param >= 0 ? juce::String (t.name) : juce::String ("NOT SET"));
        PixelFont::drawLeft (g, fit (txt, knobArea[k].getWidth()), knobArea[k], px, t.param >= 0 ? Theme::palFor (*this).ink : Theme::palFor (*this).faint);
    }
    const int tr = trackBox.getValue() - 1;
    juce::String ta = "TRACK " + juce::String (tr + 1) + ":  A = ";
    const auto& a = proc.song.mixer.trackAuto[tr][0];
    const auto& b = proc.song.mixer.trackAuto[tr][1];
    const int room = ((int) (trackArea.getWidth() / (px * PixelFont::kCellW)) - 21) / 2;
    ta += (a.valid() ? shortTargetName (a.name, room) : juce::String ("-")) + "   B = " + (b.valid() ? shortTargetName (b.name, room) : juce::String ("-"));
    PixelFont::drawLeft (g, fit (ta, trackArea.getWidth()), trackArea, px, Theme::palFor (*this).ink);
}

bool SynthPage::polarPage() const { return modern::appliesTo (*this) && modern::live().polar() && PluginEditorArea::floatingOnly; }

void SynthPage::layoutPolar()
{
    namespace P = modern::polar;
    const auto& T = modern::live(); const float px = Theme::px;
    const int gap = T.si (6), s3 = T.si (3), kh = T.si (26);
    auto r = getLocalBounds().withTrimmedLeft (T.si (2)).withTrimmedRight (T.si (2)).withTrimmedTop (T.si (2));
    auto w = [&] (const PixButton& b, float size = 13) { return P::keyW (T, b.getButtonText(), size); };
    const bool bare = browsing && underTabs;
    auto top = bare ? juce::Rectangle<int>() : r.removeFromTop (T.si (29)); if (! bare) r.removeFromTop (T.si (8));
    auto put = [&] (juce::Component& c, int ww) { c.setBounds (top.removeFromRight (std::min (ww, top.getWidth()))); top.removeFromRight (s3); };
    infoBeside = true; polarBox = {}; editorNote = {}; utilLabel = shapeInfo = {}; expandBtn.setBounds ({}); windowBtn.setBounds ({});
    put (closeBtn, w (closeBtn)); if (backBtn.isVisible()) put (backBtn, w (backBtn));
    if (browsing)
    {
        titleArea = top.toFloat();
        auto bottom = r.removeFromBottom (kh); r.removeFromBottom (gap);
        rescanBtn.setBounds (bottom.removeFromLeft (w (rescanBtn))); bottom.removeFromLeft (gap); cancelBtn.setBounds (bottom.removeFromRight (w (cancelBtn))); bottom.removeFromRight (gap); infoArea = bottom.toFloat();
        search.setBounds (r.removeFromTop (PluginSearchBar::polarHeight())); r.removeFromTop (gap); list.setBounds (PluginSearchBar::polarList (r));
        return;
    }
    infoArea = {};
    top.removeFromRight (s3 * 2);
    for (auto* b : { &chordsBtn, &instrBtn, &knobsBtn, &changeBtn }) if (b->isVisible()) put (*b, w (*b)); else b->setBounds ({});
    titleArea = top.toFloat();
    // the instrument's own settings, along the foot: ON, OUT, BEND, UTILITY, its filter and envelopes, its effects
    auto low = r.removeFromBottom (kh); r.removeFromBottom (gap);
    fxRow.setBounds (low.removeFromRight (low.getWidth() * 46 / 100)); low.removeFromRight (gap);
    if (shapeBtn.isVisible()) { shapeBtn.setBounds (low.removeFromLeft (std::min (low.getWidth() * 2 / 3, w (shapeBtn, 12)))); low.removeFromLeft (gap); shapeInfo = low.toFloat(); }
    auto mid = r.removeFromBottom (kh); r.removeFromBottom (gap);
    onBtn.setBounds (mid.removeFromLeft (T.si (46))); mid.removeFromLeft (gap);
    outBox.setBounds (mid.removeFromLeft (std::min (mid.getWidth() / 4, outBox.preferredWidth (px)))); mid.removeFromLeft (gap);
    bendBox.setBounds (mid.removeFromLeft (std::min (mid.getWidth() / 4, bendBox.preferredWidth (px)))); mid.removeFromLeft (gap);
    if (utility.isVisible()) { utilLabel = mid.removeFromLeft (T.si (52)).toFloat(); utility.setBounds (mid); }
    if (editorPage() && ! knobsShown)
    {
        editorArea.setBounds (r);
        auto key = juce::Rectangle<int> (r.getRight() - T.si (9) - w (detachBtn), r.getY() + T.si (9), w (detachBtn), T.si (28));
        detachBtn.setBounds (key); paramList.extraKeyW = detachBtn.isVisible() ? (float) key.getWidth() / T.scale + 5.0f : 0.0f;
        paramList.setBounds (r); paramList.resized(); paramList.toFront (false); detachBtn.toFront (false);
        for (auto& a : knobArea) a = {}; trackArea = {};
        return;
    }
    detachBtn.setBounds ({}); polarBox = r.toFloat();
    layoutKnobRows (r.reduced (T.si (10), T.si (10)));
}

void SynthPage::resized()
{
    if (dockView != nullptr && dockView->isVisible()) { dockView->setBounds (getLocalBounds()); dockView->resized(); }
    if (polarPage()) { layoutPolar(); return; }
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    auto r = getLocalBounds().reduced (gap);
    auto head = r.removeFromTop (rowH);
    closeBtn.setBounds (head.removeFromRight (charsW (5))); head.removeFromRight (gap);
    backBtn.setBounds (head.removeFromRight (charsW (4))); head.removeFromRight (gap);
    if (editorPage())
    {
        // (Checkpoint 13 review) EXPAND in the title row's free room (the rows below keep their places); expanded, ON beside it
        head.removeFromRight (gap * 2);
        expandBtn.setBounds (head.removeFromRight (charsW (7))); head.removeFromRight (gap);
        if (expandedNow()) { onBtn.setBounds (head.removeFromRight (charsW (4))); head.removeFromRight (gap); }
    }
    titleArea = head.toFloat();
    r.removeFromTop (gap);

    if (browsing)
    {
        auto bottom = r.removeFromBottom (rowH);
        rescanBtn.setBounds (bottom.removeFromLeft (charsW (6))); bottom.removeFromLeft (gap);
        cancelBtn.setBounds (bottom.removeFromRight (charsW (6))); bottom.removeFromRight (gap);
        infoArea = bottom.toFloat();
        r.removeFromBottom (gap);
        search.setBounds (r.removeFromTop (rowH));
        r.removeFromTop (gap);
        list.setBounds (r);
        return;
    }
    const bool ep = editorPage();
    // (PW.6, the approved hosted page) the five dials are what this page is for: what it plays into beside its title, and the rows that aren't the
    // dials' drawn together (everything still here) - the dials get their room on every window
    const bool dialsFirst = ep && PluginEditorArea::floatingOnly && ! knobsShown && ! expandedNow();
    infoBeside = dialsFirst;
    if (dialsFirst)
    {
        const float tw = PixelFont::textWidth ("INSTRUMENT 00: PLUG-IN INSTRUMENT", px) + px * 8.0f;
        infoArea = titleArea.withTrimmedLeft (std::min (titleArea.getWidth(), tw));
        auto row = r.removeFromTop (rowH);
        detachBtn.setBounds (row.removeFromRight (std::min (row.getWidth() / 3, charsW (16)))); row.removeFromRight (gap);
        const int w = (row.getWidth() - gap * 3) / 4;
        changeBtn.setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap);
        knobsBtn.setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap);
        instrBtn.setBounds (row.removeFromLeft (w)); row.removeFromLeft (gap);
        chordsBtn.setBounds (row);
        windowBtn.setBounds ({});
        fxRow.setBounds (r.removeFromBottom (rowH)); r.removeFromBottom (gap);
        auto ut = r.removeFromBottom (rowH);
        utilLabel = ut.removeFromLeft (charsW (8)).toFloat(); utility.setBounds (ut);
        r.removeFromBottom (gap);
        auto o = r.removeFromBottom (rowH);
        onBtn.setBounds (o.removeFromRight (charsW (4))); o.removeFromRight (gap);
        outBox.setBounds (o.removeFromLeft (std::min (o.getWidth() / 3, outBox.preferredWidth (px) + charsW (2)))); o.removeFromLeft (gap * 2);
        bendBox.setBounds (o.removeFromLeft (std::min (o.getWidth() / 3, bendBox.preferredWidth (px)))); o.removeFromLeft (gap * 2);
        shapeBtn.setBounds (o.removeFromLeft (std::min (o.getWidth() * 2 / 3, charsW (20)))); o.removeFromLeft (gap * 2);
        shapeInfo = o.toFloat();
        r.removeFromBottom (gap); r.removeFromTop (gap);
        editorArea.setBounds (r); paramList.setBounds (r); paramList.toFront (false);
        editorNote = {}; for (auto& a : knobArea) a = {}; trackArea = {};
        return;
    }
    if (expandedNow()) infoArea = {};   // (Checkpoint 13 review: the expanded view folds the info lines too)
    else { infoArea = r.removeFromTop (rowH * 2).toFloat(); r.removeFromTop (gap); }
    {
        auto row = r.removeFromTop (rowH);
        if (ep)
        {
            // (POLAR, PG-025) CHANGE PLUG-IN, KNOBS AND AUTO; DETACH / ATTACH on the right, as on the FX page
            detachBtn.setBounds (row.removeFromRight (charsW (PluginEditorArea::floatingOnly ? 16 : 8))); row.removeFromRight (gap);   // (M-9: its key whole)
            changeBtn.setBounds (row.removeFromLeft (charsW (17))); row.removeFromLeft (gap);
            knobsBtn.setBounds (row.removeFromLeft (std::min (row.getWidth(), charsW (20))));
            windowBtn.setBounds ({});
        }
        else
        {
            windowBtn.setBounds (row.removeFromLeft (charsW (19))); row.removeFromLeft (gap);
            changeBtn.setBounds (row.removeFromLeft (charsW (17)));
        }
    }
    if (expandedNow())
    {
        // (Checkpoint 13 review) the expanded editor view: everything under the key row is the editor's (or the knob rows')
        r.removeFromTop (gap * 2);
        utilLabel = {}; shapeInfo = {};
        if (knobsShown) layoutKnobRows (r);
        else
        {
            editorArea.setBounds (r);
            paramList.setBounds (r);
            editorNote = PluginEditorArea::floatingOnly ? juce::Rectangle<float>() : r.toFloat().withHeight ((float) rowH * 2);
            for (auto& a : knobArea) a = {};
            trackArea = {};
        }
        return;
    }
    {
        // the bottom row: BACK TO INSTRUMENT, and the chord table (for CHORD)
        auto row = r.removeFromBottom (rowH);
        instrBtn.setBounds (row.removeFromLeft (charsW (19))); row.removeFromLeft (gap * 3);
        chordsBtn.setBounds (row.getWidth() >= charsW (9) ? row.removeFromLeft (charsW (9)) : juce::Rectangle<int>());
    }
    r.removeFromBottom (gap);
    fxRow.setBounds (r.removeFromBottom (rowH));   // the instrument's own effects
    r.removeFromBottom (gap);
    {
        auto row = r.removeFromBottom (rowH);   // its UTILITY
        utilLabel = row.removeFromLeft (charsW (8)).toFloat();
        utility.setBounds (row);
    }
    r.removeFromBottom (gap);
    {
        auto row = r.removeFromBottom (rowH);   // its filter and envelopes (on the PARAMS page)
        shapeBtn.setBounds (row.removeFromLeft (std::min (row.getWidth() / 2 + charsW (2), charsW (23)))); row.removeFromLeft (gap * 2);
        shapeInfo = row.toFloat();
    }
    r.removeFromBottom (gap * 2);
    r.removeFromTop (gap);
    {
        auto row = r.removeFromTop (rowH);
        outBox.setBounds (row.removeFromLeft (std::min (row.getWidth() / 2, outBox.preferredWidth (px) + charsW (2)))); row.removeFromLeft (gap * 3);
        onBtn.setBounds (row.removeFromRight (charsW (4))); row.removeFromRight (gap);
        bendBox.setBounds (row.removeFromLeft (std::min (row.getWidth(), bendBox.preferredWidth (px))));
    }
    r.removeFromTop (gap * 3);
    if (ep && ! knobsShown)
    {
        // (POLAR, PG-025) the plug-in's own editor here, in the room the KNOBS AND AUTO rows had - (MOD-V4 C, M-9) its parameters, the editor floating
        editorArea.setBounds (r);
        paramList.setBounds (r);
        paramList.toFront (false);
        editorNote = PluginEditorArea::floatingOnly ? juce::Rectangle<float>() : r.toFloat().withHeight ((float) rowH * 2);
        for (auto& a : knobArea) a = {};
        trackArea = {};
        return;
    }
    layoutKnobRows (r);
}

void SynthPage::layoutKnobRows (juce::Rectangle<int> r)
{
    const float px = Theme::px;
    const int rowH = (int) (px * 11);
    const int gap = (int) std::max (2.0f, px * 1.5f);
    auto charsW = [px] (int chars) { return (int) (px * 6 * chars + px * 4); };
    editorArea.setBounds ({});
    paramList.setBounds ({});
    editorNote = {};
    for (int k = 0; k < kInstrumentKnobs; ++k)
    {
        auto row = r.removeFromTop (rowH); r.removeFromTop (gap);
        clearK[k].setBounds (row.removeFromRight (charsW (5))); row.removeFromRight (gap);
        learnK[k].setBounds (row.removeFromRight (charsW (5))); row.removeFromRight (gap);
        knobArea[k] = row.toFloat();
    }
    r.removeFromTop (gap * 2);
    trackArea = r.removeFromTop (rowH).toFloat();
    r.removeFromTop (gap);
    {
        auto row = r.removeFromTop (rowH);
        trackBox.setBounds (row.removeFromLeft (trackBox.preferredWidth (px))); row.removeFromLeft (gap * 2);
        learnA.setBounds (row.removeFromLeft (charsW (16))); row.removeFromLeft (gap);
        learnB.setBounds (row.removeFromLeft (std::min (row.getWidth(), charsW (16))));
    }
}
} // namespace prv::ui
