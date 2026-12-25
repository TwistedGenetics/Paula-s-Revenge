// Paula's Revenge - (Modulation V4, PW.6) the modulation dock (BankDock.h)
#include "BankDock.h"
#include "BankEdit.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"
#include "../engine/Modulation.h"

namespace prv::ui
{
namespace
{
    juce::String insNo (int i) { return juce::String::toHexString (i + 1).paddedLeft ('0', 2).toUpperCase(); }
    juce::String pctText (float a) { const int p = juce::roundToInt (a * 100.0f); return (p > 0 ? "+" : "") + juce::String (p) + "%"; }
    // a trigger that was only implied by an older source's switches, written down before a change that would alter it (SYNC to HZ ...)
    void keepTrigger (Modulator& m, int bank)
    {
        if (m.x.trig != ModTrig::AsBefore) return;
        const auto t = effectiveTrigger (m, bank);
        m.x.trig = t;
    }
}

// ---- a source's tab: its colour along the foot, how many controls it moves; clicked: shown; dragged: mapped where it is let go
struct BankDock::Tab : juce::Component
{
    Tab (BankDock& d, int k) : dock (d), index (k)
    {
        setName (bankSourceName (k));
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setMouseClickGrabsKeyboardFocus (false);
    }
    BankDock& dock;
    int index, count = 0;
    bool dragging = false;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; dock.selectSource (index); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.getDistanceFromDragStart() < 6 && ! dragging) return;
        dragging = true;
        if (auto* top = dock.getTopLevelComponent()) dock.dragSource (index, top->getLocalPoint (this, e.position), false);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        dragging = false;
        if (auto* top = dock.getTopLevelComponent()) dock.dragSource (index, top->getLocalPoint (this, e.position), true);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void paint (juce::Graphics& g) override
    {
        namespace M = modern;
        const auto& T = M::live();
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        const auto c = bankSourceColour (index);
        const bool on = dock.sel == index, en = dock.shownBank >= 0;
        g.setGradientFill (on ? juce::ColourGradient (juce::Colour (0xff3d4260), 0, r.getY(), juce::Colour (0xff283048), 0, r.getBottom(), false)
                              : juce::ColourGradient (juce::Colour (0xff364653), 0, r.getY(), juce::Colour (0xff202a35), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (on ? c : isMouseOver() ? juce::Colour (0xff52d8ff) : juce::Colour (0xff435361));
        g.drawRoundedRectangle (r, 3.0f, on ? 1.6f : 1.0f);
        g.setColour (c.withAlpha (en ? 1.0f : 0.4f));
        g.fillRect (r.reduced (2.0f, 0).removeFromBottom (2.5f));
        const float h = juce::jlimit (9.0f, 20.0f, r.getHeight() * 0.68f);
        auto f = T.label (h / T.scale);
        const float room = r.getWidth() - (count > 0 ? h * 1.5f : 4.0f), w = juce::GlyphArrangement::getStringWidth (f, getName());
        if (w > room && w > 0) f = T.label (h * room / w / T.scale);
        M::paint::text (g, getName(), r, f, en ? T.text : T.disabledText, juce::Justification::centred);
        if (count > 0) M::paint::text (g, juce::String (count), r.reduced (4.0f, 0), T.label (h * 0.86f / T.scale), c, juce::Justification::centredRight);
    }
};

// ---- a control the source moves: its name, its own signed amount, ON, OPEN (its page), X (taken off)
struct BankDock::RouteRow : juce::Component
{
    int route = -1;
    juce::String name;
    bool off = false, missing = false;
    juce::Colour colour;
    PixSlider amount { "AMOUNT" };
    PixButton onBtn { "ON", true }, openBtn { "OPEN" }, xBtn { "X" };
    RouteRow()
    {
        for (juce::Component* c : { (juce::Component*) &amount, (juce::Component*) &onBtn, (juce::Component*) &openBtn, (juce::Component*) &xBtn }) addAndMakeVisible (*c);
        for (auto* b : { &onBtn, &openBtn, &xBtn }) { b->setClickingTogglesState (false); b->textScale = 0.72f; }
        amount.labelChars = 0;
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (1);
        const int h = r.getHeight();
        xBtn.setBounds (r.removeFromRight (h)); r.removeFromRight (2);
        openBtn.setBounds (r.removeFromRight (h * 2)); r.removeFromRight (2);
        onBtn.setBounds (r.removeFromRight (juce::roundToInt (h * 1.5f))); r.removeFromRight (2);
        for (auto* b : { &xBtn, &openBtn, &onBtn }) fitKeyText (*b, 0.72f);
        amount.setBounds (r.removeFromRight (r.getWidth() / 2));
    }
    void paint (juce::Graphics& g) override
    {
        const auto& T = modern::live();
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff313a48)); g.fillRect (r.withHeight (1.0f));
        const float h = juce::jlimit (10.0f, 17.0f, r.getHeight() * 0.6f);
        g.setFont (T.label (h / T.scale));
        g.setColour (missing ? juce::Colour (0xfff0c08c) : off ? T.disabledText : T.text);
        g.drawFittedText (missing ? name + " (MISSING)" : name, r.withRight ((float) amount.getX()).reduced (3.0f, 0).toNearestInt(), juce::Justification::centredLeft, 2, 0.75f);
    }
};

BankDock::BankDock (PaulaProcessor& p) : proc (p)
{
    getProperties().set ("prvModern", true);
    for (int k = 0; k < kBankSources; ++k) { tabs[k] = std::make_unique<Tab> (*this, k); addAndMakeVisible (*tabs[k]); }
    for (auto* b : { &previewBtn, &matrixBtn, &closeBtn }) { b->setClickingTogglesState (false); b->textScale = 0.8f; }
    previewBtn.setToggleState (BankPreview::get().on(), juce::dontSendNotification);
    previewBtn.setTooltip ("PREVIEW: WHILE STOPPED, THE BANK'S SOURCES RUN SO THE RINGS' MARKERS MOVE - NO SOUND, NOTHING SAVED CHANGES");
    previewBtn.onClick = [this]
    {
        BankPreview::get().setOn (! BankPreview::get().on());
        previewBtn.setToggleState (BankPreview::get().on(), juce::dontSendNotification);
        say (BankPreview::get().on() ? juce::String ("PREVIEW ON: WHILE STOPPED, THE MARKERS MOVE AS THE SOURCES WOULD - NO SOUND") : juce::String ("PREVIEW OFF"));
    };
    addAndMakeVisible (previewBtn);
    matrixBtn.setTooltip ("MATRIX: EVERY MODULATION IN THE SONG, TO SEE AND EDIT");
    matrixBtn.onClick = [this] { if (onMatrix) onMatrix(); };
    addAndMakeVisible (matrixBtn);
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    addChildComponent (closeBtn);
    graphView = std::make_unique<ModGraph>();
    graphView->bankSource = true;
    graphView->onEdit = [this] (const juce::String& label, bool merge, std::function<void (Modulator&)> fn) { editSource (label, merge, fn); };
    graphView->onStatus = [this] (const juce::String& s) { say (s); };
    addAndMakeVisible (*graphView);
    routeView.setViewedComponent (&routeList, false);
    routeView.setScrollBarsShown (true, false);
    addAndMakeVisible (routeView);
}

BankDock::~BankDock() = default;

void BankDock::say (const juce::String& s) { lastStatus = s; if (onStatus) onStatus (s); }

const Modulator& BankDock::current() const { return shownBankSource (bankOf (proc.song, shownBank), sel, shownBank); }

void BankDock::editSource (const juce::String& label, bool merge, std::function<void (Modulator&)> fn)
{
    if (shownBank < 0) return;
    editBankSource (proc, shownBank, sel, label, merge, fn);
    if (buildKey() != shapeKey) refresh(); else syncValues();
}

void BankDock::setBank (int b)
{
    if (b == shownBank) { refresh(); return; }
    shownBank = b;
    refresh();
    resized();
}

void BankDock::selectSource (int k)
{
    sel = juce::jlimit (0, kBankSources - 1, k);
    if (onSourcePicked) onSourcePicked (sel);
    refresh();
}

juce::String BankDock::buildKey() const
{
    const auto& m = current();
    juce::String k;
    k << shownBank << "|" << sel << "|" << (int) m.source << "|" << (int) m.x.drawn << "|" << (int) (m.p[2] > 0.5f && m.source == ModSource::Lfo) << "|" << (int) effectiveTrigger (m, shownBank);
    for (int r = 0; r < kModRoutes; ++r) if (m.route[r].valid()) k << "|" << r << ":" << m.route[r].target << "," << m.route[r].param << (m.route[r].off ? "o" : "") << (m.route[r].missing ? "m" : "");
    return k;
}

void BankDock::refresh()
{
    const auto* b = bankOf (proc.song, shownBank);
    for (int k = 0; k < kBankSources; ++k)
    {
        int n = 0;
        if (b != nullptr) n = b->src[k].routes();
        tabs[k]->count = n;
        tabs[k]->setEnabled (shownBank >= 0);
        tabs[k]->repaint();
    }
    const double bpm = (double) std::max (1, proc.song.tempo);
    if (shownBank >= 0) graphView->show (current(), modBankSlot (shownBank, sel), bpm); else graphView->clear();
    graphView->sourceColour = bankSourceColour (sel);
    if (buildKey() != shapeKey) rebuild();
    syncValues();
    repaint();
}

DockField& BankDock::addField (const juce::String& name, DockField::Kind k)
{
    fields.push_back (std::make_unique<DockField> (name, k));
    addAndMakeVisible (*fields.back());
    return *fields.back();
}

void BankDock::rebuild()
{
    shapeKey = buildKey();
    fields.clear(); rows.clear();
    juce::Component::SafePointer<BankDock> safe (this);
    if (shownBank >= 0)
    {
        const auto& m = current();
        const bool env = m.source == ModSource::Env, lfo = m.source == ModSource::Lfo;
        const auto& ps = modParams (m.source);
        // a knob of the source's own (its number is what a link or automation names)
        auto knob = [&] (const juce::String& name, int i)
        {
            auto& f = addField (name, DockField::Kind::Value);
            f.defaultValue = i < (int) ps.size() ? ps[(size_t) i].def : 0.0f;
            f.format = [this, i] (float v) { auto c = current(); c.p[i] = v; return juce::String (modParamText (c, i)); };
            f.onChange = [this, i, name] (float v, bool merge) { editSource (name, merge, [i, v] (Modulator& x) { x.p[i] = v; }); };
            if (modLinkable (m.source, i))
            {
                // another source of the bank can move it (a link): dropped on it, or by its right-click
                const juce::String full = bankSourceName (sel) + ": " + name;
                const int tg = kModModBase + sel;
                f.linked = false;
                if (const auto* bk = bankOf (proc.song, shownBank)) for (const auto& o : bk->src) for (const auto& r : o.route) if (r.valid() && r.target == tg && r.param == i) f.linked = true;
                setModTarget (f, [tg, i, full] (juce::Point<float>) { return ModTargetRef { tg, i, full, {} }; });
                f.onRightClick = [safe, tg, i, full]
                {
                    if (! safe) return;
                    std::vector<MenuItem> items;
                    for (int k = 0; k < kBankSources; ++k)
                        if (k != tg - kModModBase) items.push_back ({ bankSourceName (k), [safe, k, tg, i, full] { if (safe) safe->dropSource (k, { tg, i, full, {} }); } });
                    showMenu ("WHAT MOVES " + full + "?", std::move (items));
                };
            }
            return &f;
        };
        auto ext = [&] (const juce::String& name, float def, std::function<float (const Modulator&)> get, std::function<void (Modulator&, float)> set, std::function<juce::String (float)> text)
        {
            auto& f = addField (name, DockField::Kind::Value);
            f.defaultValue = def; f.format = text;
            f.value = get (m);
            f.onChange = [this, name, set] (float v, bool merge) { editSource (name, merge, [set, v] (Modulator& x) { set (x, v); }); };
        };
        auto choice = [&] (const juce::String& name, std::function<std::vector<MenuItem>()> items)
        {
            auto& f = addField (name, DockField::Kind::Choice);
            f.onClick = [safe, name, items] { if (safe) showMenu (bankSourceName (safe->sel) + ": " + name, items()); };
        };
        auto secs = [] (float v) { const double t = modEnvSeconds (v); return t <= 0 ? juce::String ("0 MS") : t < 1 ? juce::String (juce::roundToInt (t * 1000)) + " MS" : juce::String (t, 2) + " S"; };
        auto bend = [] (float v) { const int c = juce::roundToInt ((v * 2.0f - 1.0f) * 100.0f); return c == 0 ? juce::String ("0") : (c > 0 ? "+" : "") + juce::String (c); };
        if (env)
        {
            ext ("DELAY", 0.0f, [] (const Modulator& x) { return x.x.envDelay; }, [] (Modulator& x, float v) { x.x.envDelay = v; }, secs);
            knob ("ATTACK", 0);
            ext ("HOLD", 0.0f, [] (const Modulator& x) { return x.x.envHold; }, [] (Modulator& x, float v) { x.x.envHold = v; }, secs);
            knob ("DECAY", 1); knob ("SUSTAIN", 2); knob ("RELEASE", 3);
            const char* cn[3] = { "A CURVE", "D CURVE", "R CURVE" };
            for (int c = 0; c < 3; ++c)
                ext (cn[c], 0.5f, [c] (const Modulator& x) { return (x.x.envCurve[c] + 1.0f) * 0.5f; },
                     [c] (Modulator& x, float v) { const float u = v * 2.0f - 1.0f; x.x.envCurve[c] = std::abs (u) < 0.02f ? 0.0f : u; }, bend);
        }
        else if (lfo)
        {
            if (! m.x.drawn) choice ("SHAPE", [safe] { std::vector<MenuItem> v; for (int s = 0; s < kModWaveShapes; ++s) v.push_back ({ juce::String (modWaveShapeName (s)), [safe, s] { if (safe) safe->pickShape (s); } }); return v; });
            choice ("RATE MODE", [safe]
            {
                std::vector<MenuItem> v;
                for (int s : { 1, 0 }) v.push_back ({ s ? "SYNC: A RATE FROM THE SONG'S TEMPO" : "HZ: ITS OWN RATE, WHATEVER THE TEMPO", [safe, s] { if (safe) safe->editSource (s ? "SYNC" : "HZ", false, [s, b = safe->shownBank] (Modulator& x) { keepTrigger (x, b); x.p[2] = (float) s; }); } });
                return v;
            });
            if (m.p[2] > 0.5f)
            {
                choice ("RATE", [safe]
                {
                    std::vector<MenuItem> v;
                    for (int d = modFullDivisions(); --d >= 0;)
                    {
                        const float at = (float) d / (float) (modFullDivisions() - 1);
                        v.push_back ({ juce::String (modFullDivisionName (at)), [safe, at] { if (safe) safe->editSource ("RATE", false, [at] (Modulator& x) { x.x.fullDivs = true; x.p[1] = at; }); } });
                    }
                    return v;
                });
                auto& f = *fields.back();   // (a link or a drop moves RATE as in HZ)
                const juce::String full = bankSourceName (sel) + ": RATE"; const int tg = kModModBase + sel;
                setModTarget (f, [tg, full] (juce::Point<float>) { return ModTargetRef { tg, 1, full, {} }; });
            }
            else knob ("RATE", 1);
            knob ("PHASE", 4);
            choice ("POLARITY", [safe]
            {
                std::vector<MenuItem> v;
                for (bool u : { false, true }) v.push_back ({ u ? "UNIPOLAR (0 TO +)" : "BIPOLAR (- TO +)", [safe, u] { if (safe) safe->editSource (u ? "UNIPOLAR" : "BIPOLAR", false, [u] (Modulator& x) { x.x.unipolar = u; }); } });
                return v;
            });
            if (m.x.drawn)
            {
                choice ("EDIT MODE", [safe]
                {
                    std::vector<MenuItem> v;
                    for (bool fr : { false, true }) v.push_back ({ fr ? "FREEHAND: DRAW THE LINE" : "POINTS: DRAG, DOUBLE-CLICK TO ADD, RIGHT-CLICK TO DELETE", [safe, fr] { if (safe) { safe->graphView->freehand = fr; safe->syncValues(); safe->repaint(); } } });
                    return v;
                });
                choice ("CURVE", [safe]
                {
                    std::vector<MenuItem> v;
                    for (bool sm : { false, true }) v.push_back ({ sm ? "SMOOTH" : "LINEAR", [safe, sm] { if (safe) safe->editSource (sm ? "SMOOTH" : "LINEAR", false, [sm] (Modulator& x) { x.x.smooth = sm; }); } });
                    return v;
                });
                auto& rs = addField ("RESET CURVE", DockField::Kind::Key);
                rs.setText ("RESET CURVE");
                rs.onClick = [this] { graphView->resetShape(); };
            }
        }
        const auto trig = effectiveTrigger (m, shownBank);
        choice ("TRIGGER", [safe, env]
        {
            std::vector<MenuItem> v;
            if (! env) { v.push_back ({ "FREE: RUNS ON, NOTHING STARTS IT AGAIN", [safe] { if (safe) safe->setTrigger (ModTrig::Free); } });
                         v.push_back ({ "SONG: FOLLOWS THE SONG'S POSITION", [safe] { if (safe) safe->setTrigger (ModTrig::Song); } }); }
            v.push_back ({ "TRACK: A TRACK'S NOTES", [safe] { if (safe) safe->setTrigger (ModTrig::Track); } });
            v.push_back ({ "INSTRUMENT: AN INSTRUMENT'S NOTES", [safe] { if (safe) safe->setTrigger (ModTrig::Instrument); } });
            v.push_back ({ "MANUAL: ITS TRIGGER KEY ONLY", [safe] { if (safe) safe->setTrigger (ModTrig::Manual); } });
            return v;
        });
        if (trig == ModTrig::Track)
            choice ("FROM", [safe]
            {
                std::vector<MenuItem> v { { "ANY TRACK", [safe] { if (safe) safe->setTriggerTrack (-1); } } };
                if (safe) for (int t = 0; t < std::clamp (safe->proc.song.numTracks, 1, kMixTracks); ++t)
                {
                    const auto nm = t < kMaxTracks ? juce::String (safe->proc.song.trackNames[(size_t) t]).toUpperCase() : juce::String();
                    v.push_back ({ "TRACK " + juce::String (t + 1) + (nm.isEmpty() ? "" : " " + nm), [safe, t] { if (safe) safe->setTriggerTrack (t); } });
                }
                return v;
            });
        if (trig == ModTrig::Instrument)
            choice ("FROM", [safe]
            {
                std::vector<MenuItem> v;
                if (! safe) return v;
                if (safe->shownBank < kMixInstruments) v.push_back ({ "THIS INSTRUMENT", [safe] { if (safe) safe->setTriggerInstrument (-1); } });
                for (int i = 0; i < kMaxInstruments; ++i)
                {
                    const auto& in = safe->proc.song.instruments[(size_t) i];
                    if (in.hasData() || in.isPlugin()) v.push_back ({ "INSTRUMENT " + insNo (i) + " " + juce::String (in.name).toUpperCase(), [safe, i] { if (safe) safe->setTriggerInstrument (i); } });
                }
                return v;
            });
        if (trig == ModTrig::Manual)
        {
            auto& t = addField ("TRIGGER NOW", DockField::Kind::Key);
            t.setText ("TRIGGER NOW");
            t.onHold = [this] (bool down) { if (auto* e = proc.player.mixer().bankMods.get()) e->manualTrigger (modBankSlot (shownBank, sel), down); };
        }
        if (env)
        {
            auto& os = addField ("ONE-SHOT", DockField::Kind::Key);
            os.setText ("ONE-SHOT");
            os.onClick = [this] { const bool on = current().p[5] <= 0.5f; editSource (on ? "ONE-SHOT ON" : "ONE-SHOT OFF", false, [on] (Modulator& x) { x.p[5] = on ? 1.0f : 0.0f; }); };
        }
        auto& sb = addField ("SOURCE", DockField::Kind::Key);
        sb.onClick = [this] { const bool off = ! current().x.bypass; editSource (off ? "OFF" : "ON", false, [off] (Modulator& x) { x.x.bypass = off; }); say (bankSourceName (sel) + (off ? " OFF: IT MOVES NOTHING (ITS ROUTES ARE KEPT)" : " ON")); };

        for (int r = 0; r < kModRoutes; ++r)
        {
            const auto& rt = m.route[r];
            if (! rt.valid()) continue;
            auto row = std::make_unique<RouteRow>();
            row->route = r; row->name = juce::String (rt.name).toUpperCase(); row->off = rt.off; row->missing = rt.missing;
            auto& s = row->amount;
            s.bipolar = true;
            s.setName ("AMOUNT " + juce::String (r + 1)); s.setLabel ("");
            s.defaultValue = 0.5f;
            s.format = [] (float v) { return pctText (v * 2.0f - 1.0f); };
            s.onChange = [this, r] (float v) { juce::String said; if (setBankRouteAmount (proc, shownBank, sel, r, v * 2.0f - 1.0f, true, &said)) say (said); };
            const int tg = rt.target, pm = rt.param;
            auto drop = [safe, tg, pm] { if (! safe) return; juce::String said; unmapBankSource (safe->proc, safe->shownBank, safe->sel, tg, pm, &said); safe->say (said); safe->refresh(); };
            s.onRightClick = [safe, r, drop, title = row->name]
            {
                showMenu (title, { { "INVERT", [safe, r] { if (! safe) return; juce::String said; invertBankRoute (safe->proc, safe->shownBank, safe->sel, r, &said); safe->say (said); safe->refresh(); } },
                                   { "REMOVE", [drop] { drop(); } } });
            };
            row->onBtn.setToggleState (! rt.off, juce::dontSendNotification);
            row->onBtn.onClick = [safe, r, off = rt.off] { juce::MessageManager::callAsync ([safe, r, off] { if (! safe) return; juce::String said; switchBankRoute (safe->proc, safe->shownBank, safe->sel, r, off, &said); safe->say (said); safe->refresh(); }); };
            row->openBtn.onClick = [this, r] { if (onOpenRoute) onOpenRoute (shownBank, sel, r); };
            row->xBtn.setTooltip ("TAKE IT OFF: ONLY THIS ROUTE");
            row->xBtn.onClick = [drop] { juce::MessageManager::callAsync ([drop] { drop(); }); };   // (the row goes with it)
            routeList.addAndMakeVisible (*row);
            rows.push_back (std::move (row));
        }
    }
    resized();
}

void BankDock::syncValues()
{
    const auto& m = current();
    const auto& ps = modParams (m.source);
    for (auto& f : fields)
    {
        const auto n = f->getName();
        if (f->kind == DockField::Kind::Value)
        {
            if (n == "DELAY") f->setValue (m.x.envDelay);
            else if (n == "HOLD") f->setValue (m.x.envHold);
            else if (n == "A CURVE") f->setValue ((m.x.envCurve[0] + 1.0f) * 0.5f);
            else if (n == "D CURVE") f->setValue ((m.x.envCurve[1] + 1.0f) * 0.5f);
            else if (n == "R CURVE") f->setValue ((m.x.envCurve[2] + 1.0f) * 0.5f);
            else for (int i = 0; i < (int) ps.size() && i < kModParams; ++i) if (n == juce::String (ps[(size_t) i].name)) f->setValue (m.p[i]);
            f->repaint();
        }
        else if (n == "SHAPE") f->setText (modParamText (m, 0));
        else if (n == "RATE MODE") f->setText (m.p[2] > 0.5f ? "SYNC" : "HZ");
        else if (n == "RATE") f->setText (modParamText (m, 1));
        else if (n == "POLARITY") f->setText (m.x.unipolar ? "UNIPOLAR" : "BIPOLAR");
        else if (n == "EDIT MODE") f->setText (graphView->freehand ? "FREEHAND" : "POINTS");
        else if (n == "CURVE") f->setText (m.x.smooth ? "SMOOTH" : "LINEAR");
        else if (n == "TRIGGER") f->setText (triggerName (effectiveTrigger (m, shownBank)));
        else if (n == "FROM") f->setText (triggerText().fromFirstOccurrenceOf (" ", false, false));
        else if (n == "ONE-SHOT") f->setText ("ONE-SHOT", m.p[5] > 0.5f);
        else if (n == "SOURCE") f->setText (m.x.bypass ? "SOURCE OFF" : "SOURCE ON", ! m.x.bypass);
    }
    for (auto& r : rows) if (m.route[r->route].valid()) r->amount.setValue ((m.route[r->route].amount + 1.0f) * 0.5f);
    if (shownBank >= 0) graphView->show (m, modBankSlot (shownBank, sel), (double) std::max (1, proc.song.tempo));
}

void BankDock::tick()
{
    if (shownBank < 0) return;
    auto& pv = BankPreview::get();
    pv.watched = sel;
    pv.tick (proc, shownBank);   // (M-10: runs only when PREVIEW is on and the song is stopped)
    if (previewBtn.getToggleState() != pv.on()) previewBtn.setToggleState (pv.on(), juce::dontSendNotification);
    auto* eng = proc.player.mixer().bankMods.get();
    if (eng != nullptr) eng->uiWatch.store (modBankSlot (shownBank, sel), std::memory_order_relaxed);   // (its picture moves though it moves nothing yet)
    const bool preview = pv.live (proc, shownBank);
    const int slot = modBankSlot (shownBank, sel);
    const float out = preview ? pv.out (shownBank, sel) : eng != nullptr ? eng->uiOut[slot].load (std::memory_order_relaxed) : 0.0f;
    graphView->livePos = preview ? pv.position (shownBank, sel) : eng != nullptr ? eng->uiPos[slot].load (std::memory_order_relaxed) : -1.0f;
    graphView->tick (0, out, proc.player.isPlaying() || preview);
    if (buildKey() != shapeKey) refresh();   // (the song changed under it: undo, another page)
}

juce::String BankDock::triggerText() const
{
    const auto& m = current();
    const auto t = effectiveTrigger (m, shownBank);
    if (t == ModTrig::Track) { const int tr = modNotesFrom (m); return tr < 0 ? juce::String ("TRACK ANY") : "TRACK " + juce::String (tr + 1); }
    if (t == ModTrig::Instrument) return "INSTRUMENT " + (m.x.notesInstr >= 0 ? insNo (m.x.notesInstr) : shownBank >= 0 && shownBank < kMixInstruments ? juce::String ("THIS ONE") : juce::String ("NONE"));
    return triggerName (t);
}

void BankDock::setTrigger (ModTrig t)
{
    editSource ("TRIGGER " + triggerName (t), false, [t] (Modulator& m) { m.x.trig = t; });
    refresh();
    say (bankSourceName (sel) + " TRIGGER: " + triggerText());
}
void BankDock::setTriggerTrack (int track)
{
    editSource ("TRIGGER TRACK", false, [track] (Modulator& m) { m.x.trig = ModTrig::Track; if (const int nf = notesFromParam (m.source); nf >= 0) m.p[nf] = track < 0 ? 0.0f : (float) (track + 1) / (float) kMixTracks; });
    refresh();
    say (bankSourceName (sel) + " IS TRIGGERED BY " + (track < 0 ? juce::String ("ANY TRACK'S NOTES") : "TRACK " + juce::String (track + 1) + "'S NOTES"));
}
void BankDock::setTriggerInstrument (int instr)
{
    editSource ("TRIGGER INSTRUMENT", false, [instr] (Modulator& m) { m.x.trig = ModTrig::Instrument; m.x.notesInstr = instr >= 0 && instr < kMaxInstruments ? instr : -1; });
    refresh();
    say (bankSourceName (sel) + " IS TRIGGERED BY " + (instr < 0 ? juce::String ("THIS INSTRUMENT'S NOTES") : "INSTRUMENT " + insNo (instr) + "'S NOTES"));
}

void BankDock::pickShape (int shape)
{
    const int sh = juce::jlimit (0, kModWaveShapes - 1, shape);
    editSource ("SHAPE " + juce::String (modWaveShapeName (sh)), false, [sh] (Modulator& m) { m.p[0] = (float) sh / (float) (kModWaveShapes - 1); });
    say (bankSourceName (sel) + " SHAPE: " + juce::String (modWaveShapeName (sh)));
}

bool BankDock::dropSource (int source, const ModTargetRef& to)
{
    juce::String said;
    bool ok = false;
    if (shownBank < 0 || ! to.valid()) said = "NOTHING MODULATION MOVES THERE (SWITCHES AND CHOICES ARE NEVER MOVED)";
    else if (isModModTarget (to.target) && to.target < kModModBase + kBankSources) ok = linkBankSource (proc, shownBank, source, to.target - kModModBase, to.param, to.name, &said);
    else if (const int b = bankFor (to.target); b != shownBank)
        said = b < 0 ? juce::String ("NOTHING MODULATION MOVES THERE") : "THAT IS " + bankName (proc.song, b) + "'S: ITS OWN BANK MOVES IT (THIS ONE IS " + bankName (proc.song, shownBank) + "'S)";
    else
    {
        for (const auto& o : bankRoutesOn (proc.song, shownBank, to.target, to.param)) if (o.source == source) { said = "ALREADY MAPPED: " + bankSourceName (source) + " > " + to.name + " (" + pctText (o.amount) + ")"; }
        if (said.isEmpty()) ok = mapBankSource (proc, shownBank, source, to.target, to.param, 0.35f, to.name, &said);
    }
    say (said);
    refresh();
    return ok;
}

void BankDock::dragSource (int source, juce::Point<float> at, bool done)
{
    auto* top = getTopLevelComponent();
    if (top == nullptr) return;
    juce::Component* on = nullptr;
    const auto to = modTargetAt (*top, at, &on);
    if (done)
    {
        mark.reset();
        auto* under = top->getComponentAt (at.toInt());
        if (under == nullptr || (! to.valid() && (under == this || isParentOf (under)))) { say ({}); return; }   // (let go in the dock: nothing meant)
        dropSource (source, to);
        return;
    }
    if (mark == nullptr) { mark = std::make_unique<ModDropMark>(); top->addAndMakeVisible (*mark); }
    const bool mine = to.valid() && (isModModTarget (to.target) || bankFor (to.target) == shownBank);
    mark->setVisible (to.valid());
    if (to.valid())
    {
        mark->colour = mine ? bankSourceColour (source) : juce::Colour (0xfff0a060);
        mark->setBounds (top->getLocalArea (on, to.area.isEmpty() ? on->getLocalBounds() : to.area).expanded (3));
        mark->repaint();
        say (mine ? bankSourceName (source) + " > " + to.name : to.name + " BELONGS TO ANOTHER BANK");
    }
    else say ("DRAG " + bankSourceName (source) + " ONTO A CONTROL TO MOVE IT");
}

int BankDock::preferredHeight() const { return (int) std::round (Theme::px * 74.0f); }

juce::StringArray BankDock::tabNames() const { juce::StringArray s; for (const auto& t : tabs) s.add (t->getName()); return s; }
juce::Rectangle<int> BankDock::tabBounds (int source) const { return tabs[source]->getBounds(); }
bool BankDock::tabMarked (int k) const
{
    const auto* b = bankOf (proc.song, shownBank);
    return b != nullptr && k >= 0 && k < kBankSources && b->src[k].routes() > 0;
}
juce::StringArray BankDock::fieldNames() const { juce::StringArray s; for (const auto& f : fields) s.add (f->getName()); return s; }
DockField* BankDock::field (const juce::String& n) const { for (const auto& f : fields) if (f->getName() == n) return f.get(); return nullptr; }
juce::StringArray BankDock::routeNames() const { juce::StringArray s; for (const auto& r : rows) s.add (r->name); return s; }
PixSlider* BankDock::routeAmount (int row) const { return row >= 0 && row < (int) rows.size() ? &rows[(size_t) row]->amount : nullptr; }

void BankDock::layoutFields()
{
    if (fields.empty()) return;
    const float px = Theme::px;
    auto r = fieldsArea.reduced (px);
    // rows of equal boxes, as large as they fit (big, readable words): the fewest rows whose boxes are wide enough
    const int n = (int) fields.size();
    int cols = n;
    while (cols > 3 && r.getWidth() / (float) cols < px * 27.0f) --cols;
    const int nr = (n + cols - 1) / cols;
    const float w = r.getWidth() / (float) cols, h = std::min (r.getHeight() / (float) nr, px * 17.0f);
    for (int i = 0; i < n; ++i)
        fields[(size_t) i]->setBounds (juce::Rectangle<float> (r.getX() + w * (float) (i % cols), r.getY() + h * (float) (i / cols), w, h).reduced (px * 0.7f, px * 0.5f).toNearestInt());
}

void BankDock::resized()
{
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat().reduced (px * 2.0f, px * 1.5f);
    headArea = r.removeFromTop (px * 8.5f);
    {
        auto h = headArea;
        closeBtn.setVisible (isMixerBank (shownBank) && closable && onClose != nullptr);
        const float w = std::min (h.getWidth() * 0.1f, px * 28.0f);
        if (closeBtn.isVisible()) closeBtn.setBounds (h.removeFromRight (w).reduced (px * 0.5f, 0).toNearestInt());
        matrixBtn.setBounds (h.removeFromRight (w).reduced (px * 0.5f, 0).toNearestInt());
        previewBtn.setBounds (h.removeFromRight (w).reduced (px * 0.5f, 0).toNearestInt());
        for (auto* b : { &closeBtn, &matrixBtn, &previewBtn }) fitKeyText (*b);
        headArea = h;
    }
    r.removeFromTop (px);
    const float rowH = px * 8.5f, wordW = px * 16.0f;
    {
        auto a = r.removeFromTop (rowH);
        lfoWord = a.removeFromLeft (wordW);
        for (int k = 0; k < kBankLfos; ++k) tabs[k]->setBounds (a.removeFromLeft (a.getWidth() / (float) (kBankLfos - k)).reduced (px * 0.4f, px * 0.3f).toNearestInt());
        auto b = r.removeFromTop (rowH);
        drawWord = b.removeFromLeft (wordW);
        const float each = (b.getWidth() - wordW) / 12.0f;
        for (int k = 0; k < kBankDraws; ++k) tabs[kBankDraw0 + k]->setBounds (b.removeFromLeft (each).reduced (px * 0.4f, px * 0.3f).toNearestInt());
        envWord = b.removeFromLeft (wordW);
        for (int k = 0; k < kBankEnvs; ++k) tabs[kBankEnv0 + k]->setBounds (b.removeFromLeft (each).reduced (px * 0.4f, px * 0.3f).toNearestInt());
    }
    r.removeFromTop (px);
    // the body, in the approved proportions: the graph | its settings | the controls it moves
    const float W = r.getWidth();
    auto left = r.removeFromLeft (W * 0.375f);
    hintArea = left.removeFromBottom (px * 5.5f);
    graphView->setBounds (left.toNearestInt());
    r.removeFromLeft (px * 2.0f);
    fieldsArea = r.removeFromLeft (W * 0.335f);
    r.removeFromLeft (px * 2.0f);
    routesArea = r;
    layoutFields();
    auto rr = routesArea.reduced (px);
    routesHead = rr.removeFromTop (px * 7.5f);
    routeView.setBounds (rr.toNearestInt());
    const int lh = juce::roundToInt (px * 9.0f);
    const bool scroll = lh * (int) rows.size() > routeView.getHeight();
    routeList.setSize (routeView.getWidth() - (scroll ? routeView.getScrollBarThickness() : 0), lh * (int) rows.size());
    int y = 0;
    for (auto& row : rows) { row->setBounds (0, y, routeList.getWidth(), lh); y += lh; }
}

void BankDock::paint (juce::Graphics& g)
{
    namespace M = modern;
    const auto& T = M::live();
    const float px = Theme::px;
    auto all = getLocalBounds().toFloat().reduced (1.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff212632), 0, all.getY(), juce::Colour (0xff1a2029), 0, all.getBottom(), false));
    g.fillRoundedRectangle (all, px * 1.5f);
    g.setColour (juce::Colour (0xff71618a));
    g.drawRoundedRectangle (all, px * 1.5f, 1.2f);
    auto put = [&] (const juce::String& s, juce::Rectangle<float> r, float h, juce::Colour c, juce::Justification j) { M::paint::text (g, s, r, T.label (h / T.scale), c, j); };
    {
        const auto title = "MODULATION - " + (shownBank >= 0 ? bankName (proc.song, shownBank) : juce::String ("-"));
        const float h = headArea.getHeight() * 0.78f, w = juce::GlyphArrangement::getStringWidth (T.label (h / T.scale), title) + px * 5.0f;
        auto a = headArea;
        put (title, a.removeFromLeft (std::min (a.getWidth(), w)), h, juce::Colour (0xffd1c5ea), juce::Justification::centredLeft);
        put (shownBank < 0 ? juce::String ("OPEN AN INSTRUMENT'S PAGE OR A MIXER CHANNEL") : shownBank < kMixInstruments ? juce::String ("SHARED ACROSS EDIT / PARAMS / FX 1-4")
             : shownBank == kMixerBank ? juce::String ("KEPT FROM PW.5: NOTHING NEW IS MAPPED HERE") : juce::String ("THIS CHANNEL'S STRIP AND ITS INSERTS"), a, h * 0.86f, juce::Colour (0xff8795a6), juce::Justification::centredLeft);
    }
    const float wh = lfoWord.getHeight() * 0.62f;
    put ("LFO", lfoWord, wh, juce::Colour (0xffa8a9b8), juce::Justification::centredLeft);
    put ("DRAW", drawWord, wh, juce::Colour (0xffa8a9b8), juce::Justification::centredLeft);
    put ("ENV", envWord.withTrimmedRight (px * 2.0f), wh, juce::Colour (0xffa8a9b8), juce::Justification::centredRight);
    for (auto a : { fieldsArea, routesArea })
    {
        g.setColour (juce::Colour (0xff151b24)); g.fillRoundedRectangle (a, 3.0f);
        g.setColour (juce::Colour (0xff394456)); g.drawRoundedRectangle (a, 3.0f, 1.0f);
    }
    const bool dr = graphView->editsPoints();
    put (dr ? (graphView->freehand ? juce::String ("DRAW THE LINE ACROSS THE GRAPH") : juce::String ("DRAG POINTS - DOUBLE-CLICK ADDS - RIGHT-CLICK DELETES")) : juce::String ("DRAG A TAB ONTO A CONTROL, OR RIGHT-CLICK THE CONTROL"),
         hintArea, hintArea.getHeight() * 0.84f, juce::Colour (0xff8795a6), juce::Justification::centredLeft);
    put (bankSourceName (sel) + " DESTINATIONS", routesHead, routesHead.getHeight() * 0.8f, T.accent, juce::Justification::centredLeft);
    put (juce::String ((int) rows.size()) + " OF " + juce::String (kModRoutes), routesHead, routesHead.getHeight() * 0.7f, juce::Colour (0xff8795a6), juce::Justification::centredRight);
    if (rows.empty())
    {
        g.setColour (juce::Colour (0xffa3afbc));
        g.setFont (T.label (std::min (px * 6.0f, 18.0f) / T.scale));
        g.drawFittedText ("NO DESTINATIONS YET", routeView.getBounds(), juce::Justification::centredTop, 1);
    }
}
} // namespace prv::ui
