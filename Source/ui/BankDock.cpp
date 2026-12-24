// Paula's Revenge - (Modulation V4, MOD-V4 B) the modulation dock (BankDock.h)
#include "BankDock.h"
#include "BankEdit.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"
#include "../engine/Modulation.h"
#include "../engine/DeviceMods.h"

namespace prv::ui
{
namespace
{
    // the NOTES FROM control of a source (-1: it has none)
    int notesFromParam (ModSource s)
    {
        const auto& ps = modParams (s);
        for (int i = 0; i < (int) ps.size() && i < kModParams; ++i) if (ps[(size_t) i].name == "NOTES FROM") return i;
        return -1;
    }
}

BankDock::BankDock (PaulaProcessor& p) : proc (p)
{
    for (int k = 0; k < kBankSources; ++k)
    {
        tabBtn[k] = std::make_unique<PixButton> (bankSourceName (k), true);
        tabBtn[k]->setClickingTogglesState (false);
        tabBtn[k]->textScale = 0.7f;
        tabBtn[k]->onClick = [this, k] { selectSource (k); };
        addAndMakeVisible (*tabBtn[k]);
    }
    triggerBtn.setClickingTogglesState (false);
    triggerBtn.textScale = 0.8f;
    triggerBtn.onClick = [this] { showTriggerMenu(); };
    addChildComponent (triggerBtn);
    previewBtn.setClickingTogglesState (false);
    previewBtn.textScale = 0.8f;
    previewBtn.setToggleState (BankPreview::get().on(), juce::dontSendNotification);
    previewBtn.setTooltip ("PREVIEW: WHILE STOPPED, THE BANK'S LFOS AND ENVELOPES RUN SO THE RINGS' MARKERS MOVE - NO SOUND, NOTHING SAVED CHANGES");
    previewBtn.onClick = [this]
    {
        BankPreview::get().setOn (! BankPreview::get().on());
        previewBtn.setToggleState (BankPreview::get().on(), juce::dontSendNotification);
        say (BankPreview::get().on() ? juce::String ("PREVIEW ON: WHILE STOPPED, THE MARKERS MOVE AS THE SOURCES WOULD - NO SOUND") : juce::String ("PREVIEW OFF"));
    };
    addAndMakeVisible (previewBtn);
    closeBtn.setClickingTogglesState (false);
    closeBtn.textScale = 0.8f;
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    addChildComponent (closeBtn);
    graphView = std::make_unique<ModGraph>();
    graphView->onEdit = [this] (const juce::String& label, bool merge, std::function<void (Modulator&)> fn)
    {
        if (shownBank >= 0 && editBankSource (proc, shownBank, sel, label, merge, fn)) syncValues();
    };
    graphView->onStatus = [this] (const juce::String& s) { say (s); };
    addAndMakeVisible (*graphView);
}

BankDock::~BankDock() = default;

void BankDock::say (const juce::String& s) { lastStatus = s; if (onStatus) onStatus (s); }

const Modulator* BankDock::current() const
{
    const auto* b = bankOf (proc.song, shownBank);
    return b != nullptr && sel >= 0 && sel < kBankSources ? &b->src[sel] : nullptr;
}

void BankDock::setBank (int b)
{
    if (b == shownBank) { refresh(); return; }
    shownBank = b;
    refresh();
    resized();   // (M-5: the mixer's bank shows CLOSE)
}

void BankDock::selectSource (int k)
{
    sel = juce::jlimit (0, kBankSources - 1, k);
    if (onSourcePicked) onSourcePicked (sel);
    refresh();
}

void BankDock::refresh()
{
    for (int k = 0; k < kBankSources; ++k)
    {
        tabBtn[k]->setToggleState (k == sel, juce::dontSendNotification);
        tabBtn[k]->setEnabled (shownBank >= 0);
    }
    triggerBtn.setVisible (shownBank == kMixerBank && sel >= kBankEnv0);   // (a mixer ENV: what triggers it)
    if (triggerBtn.isVisible()) triggerBtn.setButtonText ("TRIGGER: " + triggerText());
    // a bank not made yet is shown as a new one would be (its sources with their defaults): mapping a control makes it
    static const ModBank fresh = makeModBank();
    const auto* b = bankOf (proc.song, shownBank);
    const Modulator& md = b != nullptr ? b->src[sel] : fresh.src[sel];
    const double bpm = (double) std::max (1, proc.song.tempo);
    if (shownBank >= 0) graphView->show (md, modBankSlot (shownBank, sel), bpm); else graphView->clear();
    bool movesAny = false;
    for (const auto& r : md.route) movesAny = movesAny || r.valid();
    emptyText = shownBank < 0 ? "NO BANK HERE: OPEN AN INSTRUMENT'S EDIT OR FX, OR MIXER MODULATION"
              : ! movesAny ? bankSourceName (sel) + " MOVES NOTHING YET - RIGHT-CLICK A CONTROL: MAP MODULATION" : juce::String();
    if (md.source != builtFor || shownBank != builtBank || sel != builtSel || [&] { int n = 0; for (const auto& r : md.route) n += r.valid(); return n != (int) rows.size(); }())
        rebuildControls();
    syncValues();
    repaint();
}

void BankDock::rebuildControls()
{
    for (auto& k : knobs) removeChildComponent (k.s.get());
    for (auto& r : rows) removeChildComponent (r.amount.get());
    for (auto& k : keys) removeChildComponent (k.b.get());
    knobs.clear(); rows.clear(); keys.clear();
    const auto* cur = current();
    static const ModBank fresh = makeModBank();
    const Modulator& md = cur != nullptr ? *cur : fresh.src[sel];
    builtFor = md.source; builtBank = shownBank; builtSel = sel;
    if (shownBank < 0) { resized(); return; }
    const auto& ps = modParams (md.source);
    const int nf = notesFromParam (md.source);
    for (int i = 0; i < (int) ps.size() && i < kModParams; ++i)
    {
        if (i == nf) continue;   // (the trigger has its own key)
        if (ps[(size_t) i].toggle || ps[(size_t) i].name == "SHAPE")
        {
            // a switch (SYNC, RETRIG, ONE-SHOT): a key that flips it; LFO SHAPE: a key that opens the shapes
            Key k;
            k.param = i;
            k.b = std::make_unique<PixButton> (juce::String (ps[(size_t) i].name), ps[(size_t) i].toggle);
            k.b->setClickingTogglesState (false);
            k.b->textScale = 0.8f;
            k.b->setName (juce::String (ps[(size_t) i].name));
            const bool isToggle = ps[(size_t) i].toggle;
            k.b->onClick = [this, i, isToggle]
            {
                if (shownBank < 0) return;
                const auto* c = current();
                if (isToggle)
                {
                    const float v = c != nullptr && c->p[i] > 0.5f ? 0.0f : 1.0f;
                    const auto& nm = modParams (builtFor);
                    editBankSource (proc, shownBank, sel, juce::String (nm[(size_t) i].name) + (v > 0.5f ? " ON" : " OFF"), false, [i, v] (Modulator& m) { m.p[i] = v; });
                    syncValues();
                    return;
                }
                std::vector<MenuItem> items;
                juce::Component::SafePointer<BankDock> safe (this);
                for (int sh = 0; sh < kModWaveShapes; ++sh) items.push_back ({ juce::String (modWaveShapeName (sh)), [safe, sh] { if (safe) safe->pickShape (sh); } });
                showMenu (bankSourceName (sel) + " SHAPE", std::move (items));
            };
            addAndMakeVisible (*k.b);
            keys.push_back (std::move (k));
            continue;
        }
        if (! modModulatable (md.source, i)) continue;   // (anything else not continuous: not a knob here)
        Knob k;
        k.param = i;
        k.s = std::make_unique<PixSlider> (juce::String (ps[(size_t) i].name));
        auto& s = *k.s;
        s.rotary = true; s.knob = true;
        s.setName (juce::String (ps[(size_t) i].name));
        s.setLabel (juce::String (ps[(size_t) i].name));
        s.defaultValue = ps[(size_t) i].def;
        const ModSource src = md.source;
        s.format = [this, i, src] (float v)
        {
            float p[kModParams] {};
            if (const auto* c = current()) std::copy (c->p, c->p + kModParams, p);
            p[i] = v;
            return juce::String (modParamText (src, i, p));
        };
        s.onDragStart = [] {};
        s.onChange = [this, i] (float v)
        {
            if (shownBank < 0) return;
            const auto& nm = modParams (builtFor);
            editBankSource (proc, shownBank, sel, juce::String (i < (int) nm.size() ? nm[(size_t) i].name : "CONTROL"), true, [i, v] (Modulator& m) { m.p[i] = v; });
        };
        addAndMakeVisible (s);
        knobs.push_back (std::move (k));
    }
    for (int r = 0; r < kModRoutes; ++r)
    {
        if (! md.route[r].valid()) continue;
        RouteRow row;
        row.route = r;
        row.name = juce::String (md.route[r].name).toUpperCase();
        row.amount = std::make_unique<PixSlider> ("AMOUNT");
        auto& s = *row.amount;
        s.bipolar = true;
        s.setName ("AMOUNT " + juce::String (r + 1));
        s.setLabel ("");
        s.defaultValue = 0.5f;
        s.format = [] (float v) { const int pc = juce::roundToInt ((v * 2.0f - 1.0f) * 100.0f); return (pc > 0 ? "+" : "") + juce::String (pc) + "%"; };
        s.onChange = [this, r] (float v)
        {
            juce::String said;
            if (shownBank >= 0 && setBankRouteAmount (proc, shownBank, sel, r, v * 2.0f - 1.0f, true, &said)) say (said);
        };
        s.onRightClick = [this, r]
        {
            const auto* c = current();
            if (c == nullptr || ! c->route[r].valid()) return;
            const int b = shownBank, src = sel, tg = c->route[r].target, pm = c->route[r].param;
            juce::Component::SafePointer<BankDock> safe (this);
            showMenu (juce::String (c->route[r].name), { { "INVERT", [safe, b, src, r] { if (! safe) return; juce::String said; invertBankRoute (safe->proc, b, src, r, &said); safe->say (said); safe->refresh(); } },
                                                         { "REMOVE", [safe, b, src, tg, pm] { if (! safe) return; juce::String said; unmapBankSource (safe->proc, b, src, tg, pm, &said); safe->say (said); safe->refresh(); } } });
        };
        addAndMakeVisible (s);
        rows.push_back (std::move (row));
    }
    resized();
}

void BankDock::syncValues()
{
    const auto* cur = current();
    static const ModBank fresh = makeModBank();
    const Modulator& md = cur != nullptr ? *cur : fresh.src[sel];
    for (auto& k : knobs) if (k.param >= 0 && k.param < kModParams) k.s->setValue (md.p[k.param]);
    for (auto& k : keys)
        if (k.param >= 0 && k.param < kModParams)
        {
            const auto& nm = modParams (md.source);
            const juce::String n (k.param < (int) nm.size() ? nm[(size_t) k.param].name : "");
            if (k.b->getClickingTogglesState() || (k.param < (int) nm.size() && nm[(size_t) k.param].toggle)) { k.b->setButtonText (n); k.b->setToggleState (md.p[k.param] > 0.5f, juce::dontSendNotification); }
            else k.b->setButtonText (n + ": " + juce::String (modParamText (md.source, k.param, md.p)));
        }
    for (auto& r : rows) if (r.route >= 0 && md.route[r.route].valid()) r.amount->setValue ((md.route[r.route].amount + 1.0f) * 0.5f);
    if (triggerBtn.isVisible()) triggerBtn.setButtonText ("TRIGGER: " + triggerText());
}

void BankDock::tick()
{
    if (shownBank < 0) return;
    auto& pv = BankPreview::get();
    pv.tick (proc, shownBank);   // (M-10: runs only when PREVIEW is on and the song is stopped)
    if (previewBtn.getToggleState() != pv.on()) previewBtn.setToggleState (pv.on(), juce::dontSendNotification);
    const auto* eng = proc.player.mixer().bankMods.get();
    const bool preview = pv.live (proc, shownBank);
    const float out = preview ? pv.out (shownBank, sel) : eng != nullptr ? eng->uiOut[modBankSlot (shownBank, sel)].load (std::memory_order_relaxed) : 0.0f;
    graphView->tick (0, out, proc.player.isPlaying() || preview);
    // the song changed under it (undo, another page): follow
    const auto* cur = current();
    if (cur != nullptr && (cur->source != builtFor || [&] { int n = 0; for (const auto& r : cur->route) n += r.valid(); return n != (int) rows.size(); }())) refresh();
}

juce::String BankDock::triggerText() const
{
    const auto* md = current();
    if (md == nullptr || shownBank != kMixerBank) return "ANY NOTE";
    if (md->x.notesInstr >= 0) return "INSTRUMENT " + juce::String::toHexString (md->x.notesInstr + 1).paddedLeft ('0', 2).toUpperCase() + "'S NOTES";
    const int nf = notesFromParam (md->source);
    const int c = nf >= 0 ? juce::roundToInt (md->p[nf] * kMixTracks) : 0;
    return c > 0 ? "TRACK " + juce::String (c) + "'S NOTES" : juce::String ("ANY NOTE");
}

void BankDock::setMixerTrigger (int track, int instrument)
{
    if (shownBank != kMixerBank || sel < kBankEnv0) return;
    const juce::String what = instrument >= 0 ? "INSTRUMENT " + juce::String::toHexString (instrument + 1).paddedLeft ('0', 2).toUpperCase() : track >= 0 ? "TRACK " + juce::String (track + 1) : juce::String ("ANY NOTE");
    editBankSource (proc, kMixerBank, sel, "TRIGGER " + what, false, [track, instrument] (Modulator& m)
    {
        m.x.notesInstr = instrument >= 0 && instrument < kMaxInstruments ? instrument : -1;
        if (const int nf = notesFromParam (m.source); nf >= 0) m.p[nf] = notesFromValue (instrument >= 0 ? -1 : track);
    });
    say (bankSourceName (sel) + " OF THE MIXER IS TRIGGERED BY " + (instrument >= 0 ? what + "'S NOTES" : track >= 0 ? what + "'S NOTES" : what));
    refresh();
}

void BankDock::showTriggerMenu()
{
    std::vector<MenuItem> items;
    juce::Component::SafePointer<BankDock> safe (this);
    items.push_back ({ "ANY NOTE", [safe] { if (safe) safe->setMixerTrigger (-1, -1); } });
    for (int t = 0; t < std::clamp (proc.song.numTracks, 1, kMixTracks); ++t) items.push_back ({ "TRACK " + juce::String (t + 1) + "'S NOTES", [safe, t] { if (safe) safe->setMixerTrigger (t, -1); } });
    for (int i = 0; i < kMaxInstruments; ++i)
        if (proc.song.instruments[(size_t) i].hasData() || proc.song.instruments[(size_t) i].isPlugin())
            items.push_back ({ "INSTRUMENT " + juce::String::toHexString (i + 1).paddedLeft ('0', 2).toUpperCase() + "'S NOTES", [safe, i] { if (safe) safe->setMixerTrigger (-1, i); } });
    showMenu ("WHAT TRIGGERS " + bankSourceName (sel) + " OF THE MIXER?", std::move (items));
}

int BankDock::preferredHeight() const
{
    const float px = Theme::px;
    return (int) std::round (px * 72.0f);
}

void BankDock::pickShape (int shape)
{
    if (shownBank < 0) return;
    const int sh = juce::jlimit (0, kModWaveShapes - 1, shape);
    editBankSource (proc, shownBank, sel, "SHAPE " + juce::String (modWaveShapeName (sh)), false, [sh] (Modulator& m) { m.p[0] = (float) sh / (float) (kModWaveShapes - 1); });
    say (bankSourceName (sel) + " SHAPE: " + juce::String (modWaveShapeName (sh)));
    refresh();
}

juce::StringArray BankDock::keyNames() const { juce::StringArray s; for (const auto& k : keys) s.add (k.b->getName()); return s; }
PixButton* BankDock::keyNamed (const juce::String& n) const { for (const auto& k : keys) if (k.b->getName() == n) return k.b.get(); return nullptr; }

juce::StringArray BankDock::tabNames() const { juce::StringArray s; for (const auto& b : tabBtn) s.add (b->getButtonText()); return s; }
bool BankDock::tabMarked (int k) const
{
    const auto* b = bankOf (proc.song, shownBank);
    if (b == nullptr || k < 0 || k >= kBankSources) return false;
    for (const auto& r : b->src[k].route) if (r.valid()) return true;
    return false;
}
juce::StringArray BankDock::knobNames() const { juce::StringArray s; for (const auto& k : knobs) s.add (k.s->getName()); return s; }
juce::StringArray BankDock::routeNames() const { juce::StringArray s; for (const auto& r : rows) s.add (r.name); return s; }
PixSlider* BankDock::knobNamed (const juce::String& n) const { for (const auto& k : knobs) if (k.s->getName() == n) return k.s.get(); return nullptr; }
PixSlider* BankDock::routeAmount (int row) const { return row >= 0 && row < (int) rows.size() ? rows[(size_t) row].amount.get() : nullptr; }

void BankDock::resized()
{
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat().reduced (px * 2.0f);
    headArea = r.removeFromTop (px * 10.0f);
    {
        auto h = headArea;
        nameArea = h.removeFromLeft (std::min (h.getWidth() * 0.22f, px * 60.0f));
        closeBtn.setVisible (shownBank == kMixerBank && modV4Default() && onClose != nullptr);
        if (closeBtn.isVisible()) closeBtn.setBounds (h.removeFromRight (std::min (h.getWidth() * 0.10f, px * 28.0f)).reduced (px * 0.5f).toNearestInt());
        previewBtn.setBounds (h.removeFromRight (std::min (h.getWidth() * 0.12f, px * 34.0f)).reduced (px * 0.5f).toNearestInt());
        if (triggerBtn.isVisible()) triggerBtn.setBounds (h.removeFromRight (std::min (h.getWidth() * 0.28f, px * 70.0f)).reduced (px * 0.5f).toNearestInt());
        const float w = h.getWidth() / (float) kBankSources;
        for (int k = 0; k < kBankSources; ++k) tabBtn[k]->setBounds (h.removeFromLeft (w).reduced (px * 0.5f).toNearestInt());
    }
    r.removeFromTop (px * 2.0f);
    // the body: the graph | the source's knobs | the controls it moves, each with its amount
    auto graphR = r.removeFromLeft (r.getWidth() * 0.30f);
    graphView->setBounds (graphR.reduced (px).toNearestInt());
    r.removeFromLeft (px * 2.0f);
    routesArea = r.removeFromRight (r.getWidth() * 0.42f);
    // the switches and SHAPE: a row of keys under the knobs
    if (! keys.empty())
    {
        auto kr = r.removeFromBottom (px * 10.0f);
        r.removeFromBottom (px);
        const float kw = std::min (px * 40.0f, kr.getWidth() / (float) keys.size());
        for (auto& k : keys) k.b->setBounds (kr.removeFromLeft (kw).reduced (px * 0.5f).toNearestInt());
    }
    // knobs: one row (two when there are more than five), each dial as large as its cell lets its name and value fit under it
    const int n = (int) knobs.size();
    if (n > 0)
    {
        const int rowsN = n > 5 ? 2 : 1;
        const int cols = (n + rowsN - 1) / rowsN;
        const float cw = r.getWidth() / (float) cols, ch = r.getHeight() / (float) rowsN;
        const float dial = juce::jlimit (7.0f, 16.0f, std::min (ch / px - 21.0f, cw / px * 0.55f));
        for (int i = 0; i < n; ++i)
        {
            auto& s = *knobs[(size_t) i].s;
            s.dialPx = dial;
            s.setBounds (juce::Rectangle<float> (r.getX() + cw * (float) (i % cols), r.getY() + ch * (float) (i / cols), cw, ch).reduced (px * 0.5f).toNearestInt());
        }
    }
    // the routes: a row each - its name painted, its amount a bar
    {
        auto rr = routesArea;
        const float rowH = std::min (px * 12.0f, rr.getHeight() / (float) std::max (4, (int) rows.size()));
        for (auto& row : rows)
        {
            auto line = rr.removeFromTop (rowH);
            row.amount->setBounds (line.removeFromRight (line.getWidth() * 0.40f).reduced (px * 0.5f).toNearestInt());
        }
    }
    emptyArea = routesArea;
}

void BankDock::paintOverChildren (juce::Graphics& g)
{
    // each tab whose source moves something: its LED lit (over the key)
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    for (int k = 0; k < kBankSources; ++k)
        if (tabMarked (k))
        {
            const auto& b = *tabBtn[k];
            M::paint::led (g, { (float) b.getRight() - px * 3.0f, (float) b.getY() + px * 3.0f }, px * 2.4f, T, true, T.mod, 0.9f);
        }
}

void BankDock::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    auto all = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (all, px * 2.0f);
    {
        juce::Path edge; edge.addRoundedRectangle (all, px * 2.0f);
        M::paint::glowStroke (g, edge, T.mod, T.s (1), T.s (4), 0.10f);
        g.setColour (T.mod.withAlpha (0.38f));
        g.strokePath (edge, juce::PathStrokeType (std::max (1.0f, T.s (1.1f))));
    }
    g.setColour (T.text);
    g.setFont (T.label (std::min (headArea.getHeight() / T.scale * 0.72f, 16.0f)));
    g.drawFittedText ("MODULATION - " + (shownBank >= 0 ? bankName (proc.song, shownBank) : juce::String ("-")), nameArea.toNearestInt(), juce::Justification::centredLeft, 1);
    // the routes' names
    const float rowH = std::min (px * 12.0f, routesArea.getHeight() / (float) std::max (4, (int) rows.size()));
    g.setFont (T.label (std::min (rowH / T.scale * 0.62f, 12.0f)));
    auto rr = routesArea;
    for (const auto& row : rows)
    {
        auto line = rr.removeFromTop (rowH);
        g.setColour (T.text.withAlpha (0.9f));
        g.drawFittedText (row.name, line.removeFromLeft (line.getWidth() * 0.60f).reduced (px, 0).toNearestInt(), juce::Justification::centredLeft, 1);
    }
    if (emptyText.isNotEmpty())
    {
        g.setColour (T.text.withAlpha (0.6f));
        g.setFont (T.label (std::min (px * 9.0f / T.scale, 14.0f)));
        g.drawFittedText (emptyText, emptyArea.reduced (px * 2).toNearestInt(), juce::Justification::centred, 3);
    }
}
} // namespace prv::ui
