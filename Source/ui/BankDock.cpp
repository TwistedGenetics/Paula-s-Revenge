// Paula's Revenge - (Modulation V4, PW.6) the modulation dock (BankDock.h)
#include "BankDock.h"
#include <map>
#include "BankEdit.h"
#include "ChoiceBox.h"
#include "modern/ModernTheme.h"
#include "../engine/Modulation.h"
#include "../Prefs.h"
#include "modern/PolarPaint.h"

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
    // (PW.8 B) how each DRAW is being edited - its grid, SNAP, mode and picked slope - while the app runs; never the song's
    struct DrawEdits { uint64_t song = 0; std::map<int, ModGraph::DrawEdit> of; };
    DrawEdits& drawEdits() { static DrawEdits d; return d; }
    // (PW.8 review R04) CYCLE GRID, SNAP and Y SNAP as last set on this computer: the app's settings file, never the song
    ModGraph::DrawEdit drawStart() { ModGraph::DrawEdit d; const int g = prefs().getIntValue ("drawGrid", 16); d.grid = g == 8 || g == 32 ? g : 16; d.snap = prefs().getBoolValue ("drawSnap", true); d.snapLevel = prefs().getBoolValue ("drawSnapLevel", false); return d; }
    void rememberDraw (const ModGraph::DrawEdit& d)
    {
        if (const auto was = drawStart(); was.grid == d.grid && was.snap == d.snap && was.snapLevel == d.snapLevel) return;
        prefs().setValue ("drawGrid", d.grid); prefs().setValue ("drawSnap", d.snap); prefs().setValue ("drawSnapLevel", d.snapLevel);
    }
}

// (PW.8 B) the picked slope's bend, -100 % .. +100 %: dragged or clicked along its line; double-click: straight
struct BankDock::BendBar : juce::Component
{
    explicit BendBar (BankDock& d) : dock (d) { setMouseClickGrabsKeyboardFocus (false); setName ("SLOPE"); }
    BankDock& dock; juce::Colour ink; float bend = 0; bool merge = false;
    juce::Rectangle<float> track() const { return getLocalBounds().toFloat().reduced (modern::live().s (8), 0); }
    void put (const juce::MouseEvent& e) { const auto t = track(); dock.setSlopeBend (std::round (juce::jlimit (-1.0f, 1.0f, (e.position.x - t.getX()) / std::max (1.0f, t.getWidth()) * 2.0f - 1.0f) * 100.0f) / 100.0f, merge); merge = true; }
    void mouseDown (const juce::MouseEvent& e) override { merge = false; if (isEnabled() && e.getNumberOfClicks() == 1) put (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (isEnabled() && e.getNumberOfClicks() == 1) put (e); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (isEnabled()) dock.setSlopeBend (0.0f, true); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void paint (juce::Graphics& g) override
    {
        namespace P = modern::polar; const auto& T = modern::live(); const auto t = track(); const float y = t.getCentreY(), x = t.getX() + t.getWidth() * (bend + 1.0f) * 0.5f, h = T.s (5);
        const auto c = ink.withAlpha (isEnabled() ? 1.0f : 0.35f);
        g.setColour (P::col::of (0x3a4652)); g.fillRoundedRectangle (t.getX(), y - h * 0.5f, t.getWidth(), h, h * 0.5f);
        g.setColour (c); g.fillRoundedRectangle (std::min (x, t.getCentreX()), y - h * 0.5f, std::abs (x - t.getCentreX()), h, h * 0.5f);
        g.setColour (P::col::of (0x8fa2b1)); g.fillRect (t.getCentreX() - 0.5f, y - T.s (6), 1.0f, T.s (12));
        g.setColour (isMouseOverOrDragging() && isEnabled() ? c.brighter (0.4f) : c); g.fillEllipse (juce::Rectangle<float> (T.s (15), T.s (15)).withCentre ({ x, y }));
    }
};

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
        // (PW.7) the approved source key: its number in its row, its colour along the foot, how many controls it moves small beside it
        namespace M = modern; namespace P = M::polar;
        const auto& T = M::live();
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        const auto c = bankSourceColour (index);
        const bool on = dock.sel == index, en = dock.shownBank >= 0;
        const float rad = T.s (3);
        g.setGradientFill (on ? juce::ColourGradient (P::col::of (0x46415a), 0, r.getY(), P::col::of (0x27293c), 0, r.getBottom(), false)
                              : juce::ColourGradient (P::col::of (isMouseOver() ? 0x40515e : 0x35434e), 0, r.getY(), P::col::of (0x202a34), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        if (on) { g.setColour (c.withAlpha (0.10f)); g.fillRoundedRectangle (r, rad); }
        g.setColour (on ? c : isMouseOver() ? P::col::of (0x77b8cf) : P::col::of (0x465763)); g.drawRoundedRectangle (r, rad, 1.0f);
        {
            juce::Graphics::ScopedSaveState keep (g); g.reduceClipRegion (r.withTop (r.getBottom() - std::max (2.0f, T.s (2))).toNearestInt());
            g.setColour (c.withAlpha (en ? 1.0f : 0.4f)); g.fillRoundedRectangle (r, rad);
        }
        const auto num = getName().fromLastOccurrenceOf (" ", false, false);
        const auto f = T.label (std::min (P::css (14), r.getHeight() / T.scale * 0.66f)), sf = T.label (std::min (P::css (10), r.getHeight() / T.scale * 0.48f));
        const auto cs = count > 0 ? juce::String (count) : juce::String();
        const float w = juce::GlyphArrangement::getStringWidth (f, num), cw = cs.isEmpty() ? 0.0f : juce::GlyphArrangement::getStringWidth (sf, cs) + T.s (3);
        const float x = r.getCentreX() - (w + cw) * 0.5f;
        M::paint::text (g, num, juce::Rectangle<float> (x, r.getY(), w + 2.0f, r.getHeight()), f, ! en ? T.disabledText : on ? P::col::of (0xf0eaff) : T.text, juce::Justification::centredLeft);
        if (cs.isNotEmpty()) M::paint::text (g, cs, juce::Rectangle<float> (x + w + T.s (3), r.getY() - T.s (4), cw + 4.0f, r.getHeight()), sf, c, juce::Justification::centredLeft);
    }
};

// ---- a control the source moves: its name, its own signed amount, ON, OPEN (its page), X (taken off)
struct BankDock::RouteRow : juce::Component
{
    // (PW.7) the amount as the approved design writes it - a number in the source's colour in a box - turned by dragging, as before
    struct Amount : PixSlider
    {
        Amount() : PixSlider ("AMOUNT") { bipolar = true; }
        juce::Colour ink;
        void paint (juce::Graphics& g) override
        {
            namespace P = modern::polar; const auto& T = modern::live();
            const auto r = getLocalBounds().toFloat().reduced (0.5f);
            P::field (g, r, T, false);
            if (isMouseOverOrDragging()) { g.setColour (P::col::of (0x77b8cf)); g.drawRoundedRectangle (r.reduced (0.5f), T.s (3), 1.0f); }
            const auto in = r.reduced (T.s (5), 0); const float mid = in.getCentreX(), at = in.getX() + in.getWidth() * value, h = std::max (1.5f, T.s (2));
            g.setColour (ink.withAlpha (isEnabled() ? 0.8f : 0.3f)); g.fillRect (std::min (mid, at), r.getBottom() - h - T.s (2), std::max (1.0f, std::abs (at - mid)), h);
            modern::paint::text (g, format (value), r.withTrimmedBottom (T.s (3)), T.label (std::min (P::css (14), r.getHeight() / T.scale * 0.70f)), isEnabled() ? ink : T.disabledText, juce::Justification::centred);
        }
    };
    int route = -1;
    juce::String name;
    bool off = false, missing = false;
    Amount amount;
    PixButton onBtn { "ON", true }, openBtn { "OPEN" }, xBtn { "X" };
    RouteRow()
    {
        for (juce::Component* c : { (juce::Component*) &amount, (juce::Component*) &onBtn, (juce::Component*) &openBtn, (juce::Component*) &xBtn }) addAndMakeVisible (*c);
        for (auto* b : { &onBtn, &openBtn, &xBtn }) { b->setClickingTogglesState (false); b->getProperties().set ("prvModern", true); }
        amount.labelChars = 0;
    }
    void resized() override
    {
        const auto& T = modern::live();
        auto r = getLocalBounds();
        const int kh = std::min (T.si (24), r.getHeight() - 4), gap = T.si (4);
        auto put = [&] (juce::Component& c, int w, int h) { c.setBounds (r.removeFromRight (w).withSizeKeepingCentre (w, h)); r.removeFromRight (gap); };
        put (xBtn, T.si (26), kh); put (openBtn, T.si (46), kh); put (onBtn, T.si (34), kh);
        put (amount, std::min (T.si (74), std::max (40, r.getWidth() / 2)), std::min (T.si (28), r.getHeight() - 2));
    }
    void paint (juce::Graphics& g) override
    {
        namespace P = modern::polar; const auto& T = modern::live();
        auto r = getLocalBounds().toFloat();
        g.setColour (P::col::of (0x2f3c4a)); g.fillRect (r.withTop (r.getBottom() - 1.0f));
        const auto a = r.withRight ((float) amount.getX() - T.s (4)); const auto s = missing ? name + " (MISSING)" : name;
        const auto ink = missing ? P::col::reused : off ? T.disabledText : T.text;
        auto f = T.label (P::css (14)); const float w = juce::GlyphArrangement::getStringWidth (f, s);
        if (w * 0.82f <= a.getWidth()) { modern::paint::text (g, s, a, w > a.getWidth() ? f.withHorizontalScale (a.getWidth() / w) : f, ink, juce::Justification::centredLeft); return; }
        g.setFont (T.label (P::css (12))); g.setColour (ink); g.drawFittedText (s, a.toNearestInt(), juce::Justification::centredLeft, 2, 0.75f);
    }
};

BankDock::BankDock (PaulaProcessor& p) : proc (p)
{
    getProperties().set ("prvModern", true);
    for (int k = 0; k < kBankSources; ++k) { tabs[k] = std::make_unique<Tab> (*this, k); addAndMakeVisible (*tabs[k]); }
    for (auto* b : { &previewBtn, &matrixBtn, &closeBtn, &focusBtn, &foldBtn }) { b->setClickingTogglesState (false); b->getProperties().set ("prvModern", true); }
    focusBtn.setTooltip ("FOCUS: A LARGER GRAPH AND SETTINGS - BALANCED: THE PAGE'S CONTROLS GET THE ROOM BACK");
    foldBtn.setTooltip ("FOLD THE MODULATION TO ITS HEADING, OR OPEN IT AGAIN (ITS TOP EDGE CAN BE DRAGGED TOO)");
    focusBtn.onClick = [this] { askSize (size() == Size::Focus ? Size::Balanced : Size::Focus); };
    foldBtn.onClick = [this] { askSize (size() == Size::Folded ? Size::Balanced : Size::Folded); };
    addAndMakeVisible (focusBtn); addAndMakeVisible (foldBtn);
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
    graphView->onDrawKeys = [this] { rememberDraw (graphView->draw); };
    graphView->onDrawEdit = [this] { drawEdits().of[(int) editingKey] = graphView->draw; syncSlope(); repaint(); };
    bendBar = std::make_unique<BendBar> (*this); addChildComponent (*bendBar);
    for (auto* b : { &bendLess, &bendMore, &bendDown, &bendLinear, &bendUp }) { b->setClickingTogglesState (false); b->getProperties().set ("prvModern", true); b->getProperties().set ("prvTextH", modern::polar::css (13)); addChildComponent (*b); }
    bendLess.onClick = [this] { setSlopeBend (graphView->slopeBend() - 0.1f, false); }; bendMore.onClick = [this] { setSlopeBend (graphView->slopeBend() + 0.1f, false); };
    bendDown.onClick = [this] { setSlopeBend (-0.75f, false); }; bendLinear.onClick = [this] { setSlopeBend (0.0f, false); }; bendUp.onClick = [this] { setSlopeBend (0.75f, false); };
    routeView.setViewedComponent (&routeList, false);
    routeView.setScrollBarsShown (true, false);
    addAndMakeVisible (routeView);
}

BankDock::~BankDock() = default;
juce::Component& BankDock::slopeBar() const { return *bendBar; }
float BankDock::slopeBarShows() const { return bendBar->bend; }

BankDock::Size& BankDock::wanted() { static Size s = (Size) juce::jlimit (0, 2, prefs().getIntValue ("polarDockSize", 1)); return s; }
BankDock::Size BankDock::size() const { return isMixerBank (shownBank) && closable && wanted() == Size::Folded ? Size::Balanced : wanted(); }
void BankDock::askSize (Size s)
{
    if (! (isMixerBank (shownBank) && closable && s == Size::Folded)) { wanted() = s; prefs().setValue ("polarDockSize", (int) s); }   // (the mixer's is closed, not kept folded everywhere)
    if (onSize) onSize (s); else resized();
}
void BankDock::mouseDrag (const juce::MouseEvent& e)
{
    if (gripped || (float) e.getMouseDownY() > modern::live().s (30) || std::abs (e.getDistanceFromDragStartY()) < juce::roundToInt (modern::live().s (26))) return;
    gripped = true;
    const int to = juce::jlimit (0, 2, (int) size() + (e.getDistanceFromDragStartY() < 0 ? 1 : -1));
    if (to != (int) size()) askSize ((Size) to);
}
void BankDock::mouseDoubleClick (const juce::MouseEvent& e) { if ((float) e.y < modern::live().s (34)) askSize (size() == Size::Folded ? Size::Balanced : Size::Folded); }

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
    if (auto& de = drawEdits(); editingKey != shownBank * kBankSources + sel || de.song != proc.songInstance)
    {
        // each DRAW is edited its own way (another song: from the start again)
        if (de.song != proc.songInstance) { de.song = proc.songInstance; de.of.clear(); }
        editingKey = shownBank * kBankSources + sel; const auto it = de.of.find ((int) editingKey); graphView->draw = it != de.of.end() ? it->second : drawStart();
    }
    if (shownBank >= 0) graphView->show (current(), modBankSlot (shownBank, sel), bpm); else graphView->clear();
    graphView->sourceColour = bankSourceColour (sel); graphView->title = bankSourceName (sel);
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
                    for (bool fr : { false, true }) v.push_back ({ fr ? "FREE DRAW: DRAW THE LINE ACROSS THE GRAPH" : "POINTS: DRAG, DOUBLE-CLICK TO ADD, RIGHT-CLICK TO DELETE", [safe, fr] { if (safe) { safe->graphView->draw.free = fr; safe->graphView->onDrawEdit(); safe->syncValues(); } } });
                    return v;
                });
                choice ("SHAPE", [safe]
                {
                    // a shape to start from (one undo step); and PW.6's smoothing of the whole line, kept for the songs that have it
                    std::vector<MenuItem> v; const auto names = ModGraph::shapeNames();
                    for (int k = 0; k < names.size(); ++k) v.push_back ({ names[k], [safe, k, nm = names[k]] { if (safe) { safe->editSource ("SHAPE " + nm, false, [k] (Modulator& x) { ModGraph::presetShape (x.x, k); }); safe->graphView->draw.slope = 0; safe->graphView->onDrawEdit(); } } });
                    const bool sm = safe && safe->current().x.smooth;
                    v.push_back ({ sm ? "SMOOTHED LINE: OFF" : "SMOOTHED LINE: ON (EASED IN AND OUT OF EVERY POINT)", [safe, sm] { if (safe) safe->editSource (sm ? "LINEAR" : "SMOOTH", false, [sm] (Modulator& x) { x.x.smooth = ! sm; }); } });
                    return v;
                });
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
        if (lfo && m.x.drawn)
        {
            auto& rs = addField ("RESET CURVE", DockField::Kind::Key);
            rs.setText ("RESET SHAPE");
            rs.onClick = [this] { graphView->resetShape(); graphView->draw.slope = 0; graphView->onDrawEdit(); };
        }
        sb.onClick = [this] { const bool off = ! current().x.bypass; editSource (off ? "OFF" : "ON", false, [off] (Modulator& x) { x.x.bypass = off; }); say (bankSourceName (sel) + (off ? " OFF: IT MOVES NOTHING (ITS ROUTES ARE KEPT)" : " ON")); };

        for (int r = 0; r < kModRoutes; ++r)
        {
            const auto& rt = m.route[r];
            if (! rt.valid()) continue;
            auto row = std::make_unique<RouteRow>();
            row->route = r; row->name = juce::String (rt.name).toUpperCase(); row->off = rt.off; row->missing = rt.missing;
            row->amount.ink = bankSourceColour (sel);
            PixSlider& s = row->amount;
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
        else if (n == "SHAPE") { const int k = m.x.drawn ? ModGraph::presetOf (m.x) : -1; f->setText (! m.x.drawn ? modParamText (m, 0) : k >= 0 ? ModGraph::shapeNames()[k] : m.x.smooth ? "DRAWN, SMOOTHED" : "DRAWN"); }
        else if (n == "RATE MODE") f->setText (m.p[2] > 0.5f ? "SYNC" : "HZ");
        else if (n == "RATE") f->setText (modParamText (m, 1));
        else if (n == "POLARITY") f->setText (m.x.unipolar ? "UNIPOLAR" : "BIPOLAR");
        else if (n == "EDIT MODE") f->setText (graphView->draw.free ? "FREE DRAW" : "POINTS");
        else if (n == "TRIGGER") f->setText (triggerName (effectiveTrigger (m, shownBank)));
        else if (n == "FROM") f->setText (triggerText().fromFirstOccurrenceOf (" ", false, false));
        else if (n == "ONE-SHOT") f->setText ("ONE-SHOT", m.p[5] > 0.5f);
        else if (n == "SOURCE") f->setText (m.x.bypass ? "SOURCE OFF" : "SOURCE ON", ! m.x.bypass);
    }
    for (auto& r : rows) if (m.route[r->route].valid()) r->amount.setValue ((m.route[r->route].amount + 1.0f) * 0.5f);
    if (shownBank >= 0) graphView->show (m, modBankSlot (shownBank, sel), (double) std::max (1, proc.song.tempo));
    syncSlope();
}

void BankDock::setSlopeBend (float b, bool merge) { graphView->bendSlope (graphView->slopePicked(), juce::jlimit (-1.0f, 1.0f, b), merge); }
void BankDock::syncSlope()
{
    if (! slopeShown()) return;
    const float b = graphView->slopeBend(); const bool ok = ! graphView->slopeFlat (graphView->slopePicked());
    bendBar->ink = bankSourceColour (sel); if (bendBar->bend != b || bendBar->isEnabled() != ok) { bendBar->bend = b; bendBar->setEnabled (ok); bendBar->repaint(); repaint (slopeArea.getSmallestIntegerContainer()); }
    for (auto* k : { &bendLess, &bendMore, &bendDown, &bendLinear, &bendUp }) k->setEnabled (ok);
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

int BankDock::preferredHeight() const
{
    // the approved dock's own sizes: its heading 36, the graph 185 (210 in a window 1800 wide), the settings 103, the hint 25; FOCUS: 50 more
    const auto& T = modern::live();
    if (size() == Size::Folded) return T.si (37);
    const bool wide = getParentWidth() >= 1800;
    return T.si ((wide ? 378.0f : 353.0f) + (size() == Size::Focus ? 50.0f : 0.0f));
}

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
    const auto& T = modern::live();
    const auto r = fieldsArea.reduced (T.s (7), T.s (6));
    const int cols = fieldCols (fieldsArea.getWidth()), nr = ((int) fields.size() + cols - 1) / cols;
    const float gx = T.s (6), w = (r.getWidth() - gx * (float) (cols - 1)) / (float) cols, h = r.getHeight() / (float) std::max (2, nr);
    if (graphView->drawEditor() && nr == 2 && (int) fields.size() < cols * 2)
    {
        // (PW.8 B, as approved) SHAPE takes the room to spare on the second line
        int at = 0; const int wide = cols * 2 - (int) fields.size() + 1;
        for (auto& f : fields)
        {
            const int span = f->getName() == "SHAPE" ? wide : 1;
            f->setBounds (juce::Rectangle<float> (r.getX() + (w + gx) * (float) (at % cols), r.getY() + h * (float) (at / cols), w * (float) span + gx * (float) (span - 1), h - T.s (4)).toNearestInt()); at += span;
        }
        return;
    }
    for (int i = 0; i < (int) fields.size(); ++i)
        fields[(size_t) i]->setBounds (juce::Rectangle<float> (r.getX() + (w + gx) * (float) (i % cols), r.getY() + h * (float) (i / cols), w, h - T.s (4)).toNearestInt());
}

// three across, as approved; an envelope's or a drawn shape's more settings: narrower ones, as many as stay readable
int BankDock::fieldCols (float width) const
{
    const auto& T = modern::live(); const int n = (int) fields.size(), most = std::max (3, (int) (width / T.s (graphView->drawEditor() ? 84.0f : 100.0f)));
    int c = graphView->drawEditor() ? std::min (5, most) : 3; while (c < most && (n + c - 1) / c > 2) ++c;
    return c;
}

void BankDock::resized()
{
    const auto& T = modern::live();
    auto r = getLocalBounds().toFloat().reduced (T.s (6));
    const bool open = size() != Size::Folded;
    {
        auto h = r.removeFromTop (T.s (25));
        closeBtn.setVisible (false);
        focusBtn.setButtonText (! open ? "EXPAND" : size() == Size::Focus ? "BALANCED" : "FOCUS");
        focusBtn.setToggleState (size() == Size::Focus, juce::dontSendNotification);
        foldBtn.setButtonText (open ? juce::String::fromUTF8 ("\xe2\x88\x92") : juce::String ("+"));
        const auto f = T.label (modern::polar::css (12));
        for (auto* b : { &foldBtn, &focusBtn, &matrixBtn, &previewBtn })
        {
            b->setBounds (h.removeFromRight (std::max (T.s (22), juce::GlyphArrangement::getStringWidth (f, b->getButtonText().toUpperCase()) + T.s (17))).toNearestInt());
            h.removeFromRight (T.s (4));
        }
        headArea = h;
    }
    for (auto& t : tabs) t->setVisible (open);
    for (auto& f : fields) f->setVisible (open);
    graphView->setVisible (open); routeView.setVisible (open);
    if (! open) { for (juce::Component* c : { (juce::Component*) bendBar.get(), (juce::Component*) &bendLess, (juce::Component*) &bendMore, (juce::Component*) &bendDown, (juce::Component*) &bendLinear, (juce::Component*) &bendUp }) c->setVisible (false); return; }
    r.removeFromTop (T.s (5));
    hintArea = r.removeFromBottom (T.s (15)); r.removeFromBottom (T.s (6));
    // the approved proportions: the sources 18 (never under 195), the graph over its settings 45, what it moves 37
    const float gap = T.s (6), W = r.getWidth() - gap * 2, src = std::max (T.s (195), W * 0.18f), mid = (W - src) * 45.0f / 82.0f;
    sourcesArea = r.removeFromLeft (src); r.removeFromLeft (gap);
    auto m = r.removeFromLeft (mid); r.removeFromLeft (gap);
    routesArea = r;
    {
        auto a = sourcesArea.reduced (T.s (7), T.s (6));
        const float g = T.s (3), wordH = T.s (17), kh = juce::jlimit (T.s (18), T.s (30), (a.getHeight() - wordH * 3 - g * 8) / 5.0f), spare = std::max (0.0f, a.getHeight() - wordH * 3 - kh * 5 - g * 5) / 2.0f;
        const float kw = (a.getWidth() - g * 3) / 4.0f;
        auto bank = [&] (juce::Rectangle<float>& word, int first, int n)
        {
            word = a.removeFromTop (wordH); a.removeFromTop (g);
            for (int k = 0; k < n; ++k)
            {
                const float x = a.getX() + (kw + g) * (float) (k % 4), y = a.getY() + (kh + g) * (float) (k / 4);
                tabs[first + k]->setBounds (juce::Rectangle<float> (x, y, kw, kh).toNearestInt());
            }
            a.removeFromTop ((kh + g) * (float) ((n + 3) / 4) - g + spare);
        };
        bank (lfoWord, 0, kBankLfos); bank (drawWord, kBankDraw0, kBankDraws); bank (envWord, kBankEnv0, kBankEnvs);
    }
    {
        const int cols = fieldCols (m.getWidth()), nr = std::max (2, ((int) fields.size() + cols - 1) / cols);
        fieldsArea = m.removeFromBottom (std::min (T.s (8.0f + 47.5f * (float) nr), m.getHeight() * 0.62f)); m.removeFromBottom (T.s (4));
        graphView->setBounds (m.toNearestInt());
    }
    layoutFields();
    auto rr = routesArea.reduced (T.s (6));
    routesHead = rr.removeFromTop (T.s (24)); rr.removeFromTop (T.s (3));
    {
        const bool on = slopeShown(); for (juce::Component* c : { (juce::Component*) bendBar.get(), (juce::Component*) &bendLess, (juce::Component*) &bendMore, (juce::Component*) &bendDown, (juce::Component*) &bendLinear, (juce::Component*) &bendUp }) c->setVisible (on);
        slopeArea = {};
        if (on)
        {
            const bool tip = rr.getHeight() > T.s (215); const float kh = T.s (26);
            slopeArea = rr.removeFromBottom (T.s (18) + T.s (20) + T.s (17) + T.s (5) + kh * 2 + T.s (6) + (tip ? T.s (34) : 0.0f)); rr.removeFromBottom (T.s (5));
            auto a = slopeArea.reduced (T.s (8), T.s (7)); slopeHead = a.removeFromTop (T.s (20)); slopeName = a.removeFromTop (T.s (17)); a.removeFromTop (T.s (5));
            auto l = a.removeFromTop (kh); a.removeFromTop (T.s (6)); bendLess.setBounds (l.removeFromLeft (T.s (30)).toNearestInt()); bendMore.setBounds (l.removeFromRight (T.s (30)).toNearestInt()); bendBar->setBounds (l.reduced (T.s (2), 0).toNearestInt());
            l = a.removeFromTop (kh); const float w = (l.getWidth() - T.s (8)) / 3.0f; for (auto* b : { &bendDown, &bendLinear, &bendUp }) { b->setBounds (l.removeFromLeft (w).toNearestInt()); l.removeFromLeft (T.s (4)); }
            slopeTip = tip ? a.withTrimmedTop (T.s (3)) : juce::Rectangle<float>();
        }
        syncSlope();
    }
    routeView.setBounds (rr.toNearestInt());
    const int lh = juce::jlimit (T.si (28), T.si (40), rows.empty() ? 1 : routeView.getHeight() / (int) rows.size());
    const bool scroll = lh * (int) rows.size() > routeView.getHeight();
    routeList.setSize (routeView.getWidth() - (scroll ? routeView.getScrollBarThickness() : 0), lh * (int) rows.size());
    int y = 0;
    for (auto& row : rows) { row->setBounds (0, y, routeList.getWidth(), lh); y += lh; }
}

void BankDock::paint (juce::Graphics& g)
{
    namespace M = modern; namespace P = M::polar;
    const auto& T = M::live();
    const auto all = getLocalBounds().toFloat().reduced (0.5f);
    g.setGradientFill (juce::ColourGradient (P::col::of (0x252a35), 0, all.getY(), P::col::of (0x1a202a), 0, all.getBottom(), false));
    g.fillRoundedRectangle (all, T.s (5));
    g.setColour (P::col::dockEdge); g.drawRoundedRectangle (all, T.s (5), 1.0f);
    g.setColour (P::col::of (0x8d7fb4)); g.fillRoundedRectangle (juce::Rectangle<float> (T.s (35), T.s (3)).withCentre ({ all.getCentreX(), all.getY() + T.s (1.5f) }), T.s (1.5f));   // (its grip)
    auto put = [&] (const juce::String& s, juce::Rectangle<float> r, float px, juce::Colour c, juce::Justification j) { M::paint::text (g, s, r, T.label (P::css (px)), c, j); };
    {
        const auto title = juce::String::fromUTF8 ("MODULATION \xe2\x80\x94 ") + (shownBank < 0 ? juce::String ("-") : shownBank < kMixInstruments
                               ? insNo (shownBank) + juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String (proc.song.instruments[(size_t) shownBank].name).toUpperCase() : bankName (proc.song, shownBank));
        auto a = headArea; const float w = juce::GlyphArrangement::getStringWidth (T.label (P::css (15)), title);
        put (title, a.removeFromLeft (std::min (a.getWidth(), w + T.s (3))), 15, P::col::dockHead, juce::Justification::centredLeft); a.removeFromLeft (T.s (5));
        put (shownBank < 0 ? juce::String ("OPEN AN INSTRUMENT'S PAGE OR A MIXER CHANNEL") : shownBank < kMixInstruments ? juce::String::fromUTF8 ("SHARED ACROSS EDIT / PARAMS / FX 1\xe2\x80\x93""4")
             : shownBank == kMixerBank ? juce::String ("KEPT FROM PW.5: NOTHING NEW IS MAPPED HERE") : juce::String ("THIS CHANNEL'S STRIP AND ITS INSERTS"), a, 12, P::col::of (0xa6b3bf), juce::Justification::centredLeft);
    }
    if (size() == Size::Folded) return;
    auto box = [&] (juce::Rectangle<float> a, juce::uint32 fill) { g.setColour (P::col::of (fill)); g.fillRoundedRectangle (a, T.s (4)); g.setColour (P::col::of (0x3e4957)); g.drawRoundedRectangle (a.reduced (0.5f), T.s (4), 1.0f); };
    box (sourcesArea, 0x1a232e); box (fieldsArea, 0x1d2631); box (routesArea, 0x18202a);
    put ("LFO", lfoWord, 11, P::col::of (0xa5b0be), juce::Justification::centredLeft);
    put ("DRAW", drawWord, 11, P::col::of (0xa5b0be), juce::Justification::centredLeft);
    put ("ENV", envWord, 11, P::col::of (0xa5b0be), juce::Justification::centredLeft);
    if (slopeShown())
    {
        const int k = graphView->slopePicked(), pc = juce::roundToInt (graphView->slopeBend() * 100.0f);
        box (slopeArea, 0x202833);
        put ("SELECTED SLOPE", slopeHead, 14, P::col::of (0xbdeee5), juce::Justification::centredLeft); put ((pc > 0 ? "+" : "") + juce::String (pc) + "%", slopeHead, 17, bankSourceColour (sel), juce::Justification::centredRight);
        put ("POINT " + juce::String (k + 1) + juce::String::fromUTF8 (" \xe2\x86\x92 POINT ") + juce::String (k + 2) + (graphView->slopeFlat (k) ? " (LEVEL: NOTHING TO BEND)" : ""), slopeName, 13, P::col::of (0x9db0bd), juce::Justification::centredLeft);
        if (! slopeTip.isEmpty()) { g.setFont (T.label (P::css (12))); g.setColour (P::col::of (0xa8b5c2)); g.drawFittedText ("Each slope has its own bend. Drag its diamond up or down, or pick it and set it here.", slopeTip.toNearestInt(), juce::Justification::topLeft, 2, 0.8f); }
        put (juce::String (graphView->numPoints()) + juce::String::fromUTF8 (" POINTS \xc2\xb7 ") + juce::String (graphView->numPoints() - 1) + " SLOPES", hintArea.withTrimmedRight (T.s (3)), 11, P::col::of (0xa3b1be), juce::Justification::centredRight);
    }
    const bool dr = graphView->editsPoints();
    put (dr ? (graphView->draw.free ? juce::String::fromUTF8 ("FREE DRAW \xc2\xb7 CLICK AND DRAG ACROSS THE GRAPH \xc2\xb7 SWITCH TO POINTS TO REFINE ITS SLOPES") : juce::String::fromUTF8 ("DRAG POINTS \xc2\xb7 DOUBLE-CLICK ADDS \xc2\xb7 RIGHT-CLICK DELETES \xc2\xb7 DRAG DIAMONDS TO BEND"))
            : juce::String::fromUTF8 ("DRAG A SOURCE TO A CONTROL \xc2\xb7 DRAG ITS COLOURED RING TO CHANGE DEPTH \xc2\xb7 RIGHT-CLICK TO INSPECT"),
         hintArea.withTrimmedLeft (T.s (3)), 11, P::col::of (0xa3b1be), juce::Justification::centredLeft);
    put (bankSourceName (sel) + juce::String::fromUTF8 (" \xc2\xb7 DESTINATIONS"), routesHead.withTrimmedLeft (T.s (2)), 14, P::col::of (0x63d6f8), juce::Justification::centredLeft);
    put (rows.size() >= (size_t) kModRoutes ? juce::String ((int) rows.size()) + " OF " + juce::String (kModRoutes) : juce::String ((int) rows.size()), routesHead.withTrimmedRight (T.s (3)), 14, P::col::of (0x63d6f8), juce::Justification::centredRight);
    g.setColour (P::col::of (0x3a4b59)); g.fillRect (routesHead.withTop (routesHead.getBottom()).withHeight (1.0f));
    if (rows.empty()) put ("NO DESTINATIONS YET", routeView.getBounds().toFloat().withHeight (T.s (36)), 13, P::col::of (0xa3afbc), juce::Justification::centredLeft);
}
} // namespace prv::ui
