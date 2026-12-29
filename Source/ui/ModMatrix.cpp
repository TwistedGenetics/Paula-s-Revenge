// Paula's Revenge - (PW.6) the project's modulation matrix (ModMatrix.h)
#include "ModMatrix.h"
#include "../engine/DrumLab.h"
#include "modern/PolarPage.h"
#include "BankEdit.h"
#include "ChoiceBox.h"
#include "ModPage.h"
#include "modern/ModernTheme.h"
#include "../engine/Modulation.h"
#include "../engine/BuiltinSynths.h"

namespace prv::ui
{
std::vector<ModTargetRef> bankTargets (PaulaProcessor& proc, int bank)
{
    std::vector<ModTargetRef> out;
    const auto& s = proc.song;
    auto add = [&] (int t, int p, const juce::String& n) { if (bankFor (t) == bank && bankTargetOk (t, p)) out.push_back ({ t, p, n, {} }); };
    // a hosted plug-in's: its five dials and whatever is moved already (its whole list is on its own page: it can be thousands)
    auto hosted = [&] (int t, const std::vector<HostDial>& dials, const juce::String& who)
    {
        auto* inst = proc.hostedInstanceFor (t);
        if (inst == nullptr) return;
        std::set<int> want;
        for (const auto& d : dials) if (d.used()) { const int i = PluginHost::parameterIndexForId (*inst, juce::String (d.id)); if (i >= 0) want.insert (i); }
        if (const auto* b = bankOf (s, bank)) for (const auto& m : b->src) for (const auto& r : m.route) if (r.valid() && ! r.missing && r.target == t) want.insert (r.param);
        for (int i : want) if (i < inst->getParameters().size()) add (t, i, who + ": " + PluginHost::parameterName (*inst, i));
    };
    auto slots = [&] (int n, std::function<int (int)> at)
    {
        for (int k = 0; k < n; ++k)
        {
            const int sl = at (k);
            const auto& fx = s.mixer.slot (sl);
            if (fx.type == FxType::None) continue;
            if (fx.type == FxType::Plugin) { hosted (sl, fx.dials, "FX " + juce::String (k + 1) + " " + juce::String (fx.pluginName).toUpperCase()); continue; }
            const auto& ps = fxParams (fx.type);
            for (int p = 0; p < (int) ps.size() && p < kFxParams; ++p) if (ps[(size_t) p].target() && ! ps[(size_t) p].toggle) add (sl, p, ModPage::targetName (proc, sl, p));
        }
    };
    auto eqPoints = [&] (const ChannelEq& eq, int t, const juce::String& who)
    {
        static const char* w[] = { "FREQ", "GAIN", "Q" };
        for (int b = 0; b < kEqBands; ++b) if (eq.band[b].used) for (int c = 0; c < 3; ++c) add (t, b * kModEqPointParams + c, who + " EQ: POINT " + juce::String (b + 1) + " " + w[c]);
    };
    if (bank >= 0 && bank < kMixInstruments)
    {
        const auto& in = s.instruments[(size_t) bank];
        const juce::String who = bankName (s, bank);
        if (in.isBuiltin())
        {
            const auto& ps = builtinParams (in.pluginKey);
            for (int p = 0; p < (int) ps.size(); ++p) if (in.isDrumLab()) { if (drumParamMoves (*in.kit.get(), p / kDrumLaneParams, p % kDrumLaneParams)) add (kAutoInstrumentBase + bank, p, "DRUM LAB: " + juce::String (drumParamName (*in.kit.get(), p / kDrumLaneParams, p % kDrumLaneParams))); }   // (item 34)
                else if (ps[(size_t) p].kind != 3) add (kAutoInstrumentBase + bank, p, juce::String (in.pluginName) + ": " + juce::String (ps[(size_t) p].name));
        }
        else if (in.isPlugin()) hosted (kAutoInstrumentBase + bank, in.dials, juce::String (in.pluginName).toUpperCase());
        for (int p = 0; p < kModInstStripParams; ++p) if (whyNotMoved (s, kModInstStripBase + bank, p).isEmpty()) add (kModInstStripBase + bank, p, who + ": " + instStripParamName (p));
        eqPoints (in.eq, kModEqInstBase + bank, who);
        slots (kInstInserts, [bank] (int k) { return instrumentSlot (bank, k); });
    }
    else if (isChannelBank (bank))
    {
        const int c = bank - kChanBank0;
        const juce::String who = bankName (s, bank);
        if (c < kChanBankGroup)
        {
            add (kModStripBase + c, 0, who + ": VOLUME"); add (kModStripBase + c, 1, who + ": SEND A"); add (kModStripBase + c, 2, who + ": SEND B"); add (kModStripBase + c, kModStripPan, who + ": PAN");
            slots (kChannelInserts, [c] (int k) { return trackSlot (c, k); });
        }
        else if (c < kChanBankReturn)
        {
            static const char* w[] = { "VOLUME", "SEND A", "SEND B", "BALANCE" };
            for (int p = 0; p < kModGroupStripParams; ++p) add (kModGroupStripBase + c - kChanBankGroup, p, who + ": " + w[p]);
            slots (kChannelInserts, [g = c - kChanBankGroup] (int k) { return groupSlot (g, k); });
        }
        else if (c < kChanBankMaster)
        {
            add (kModReturnStripBase + c - kChanBankReturn, 0, who + ": VOLUME"); add (kModReturnStripBase + c - kChanBankReturn, 1, who + ": BALANCE");
            slots (kChannelInserts, [r = c - kChanBankReturn] (int k) { return returnSlot (r, k); });
        }
        else { add (kModMasterStrip, 0, "MASTER: VOLUME"); slots (kChannelInserts, [] (int k) { return masterSlot (k); }); }
        eqPoints (s.mixer.eqOfChannel (c), kModEqBase + c, who);
    }
    return out;
}

namespace
{
    constexpr float kCols[] = { 0.0f, 0.095f, 0.40f, 0.585f, 0.68f, 0.80f, 0.845f, 0.895f, 0.945f, 1.0f };   // source, destination, amount, polarity, trigger, on, live, open, remove
    const char* const kHeads[] = { "SOURCE", "DESTINATION", "AMOUNT", "POLARITY", "TRIGGER", "ON", "LIVE", "", "" };
}

struct ModMatrix::GroupHead : juce::Component
{
    int bank; bool open; juce::String title, scope, meta;
    std::function<void()> onToggle;
    GroupHead (int b, bool o) : bank (b), open (o) {}
    void mouseUp (const juce::MouseEvent&) override { if (onToggle) { auto f = onToggle; juce::MessageManager::callAsync (f); } }
    void paint (juce::Graphics& g) override
    {
        namespace M = modern; const auto& T = M::live();
        auto r = getLocalBounds().toFloat();
        if (T.polar())
        {
            namespace P = M::polar; auto a = r.removeFromTop (T.s (33)); g.setColour (P::col::of (0x293743)); g.fillRoundedRectangle (a, T.s (3)); g.setColour (P::col::of (0x394d5a)); g.drawRoundedRectangle (a.reduced (0.5f), T.s (3), 1.0f);
            auto in = a.reduced (T.s (9), 0); const auto tri = in.removeFromLeft (T.s (15)).withSizeKeepingCentre (T.s (8), T.s (8)).translated (-T.s (3), 0); juce::Path p;
            if (open) p.addTriangle (tri.getTopLeft(), tri.getTopRight(), { tri.getCentreX(), tri.getBottom() }); else p.addTriangle (tri.getTopLeft(), tri.getBottomLeft(), { tri.getRight(), tri.getCentreY() });
            g.setColour (P::col::of (0x65cbe8)); g.fillPath (p);
            M::paint::text (g, meta, in, T.label (P::css (11.5f)), P::col::of (0xc4d1db), juce::Justification::centredRight);
            const auto f = T.label (P::css (14)); const float tw = juce::GlyphArrangement::getStringWidth (f, title); M::paint::text (g, title, in, f, P::col::of (0x65cbe8), juce::Justification::centredLeft);
            M::paint::text (g, scope, in.withTrimmedLeft (tw + T.s (9)), T.label (P::css (11.5f)), P::col::soft, juce::Justification::centredLeft);
            if (open) for (int k = 0; k < 9; ++k) M::paint::text (g, kHeads[k], { r.getX() + 8.0f + (r.getWidth() - 16.0f) * kCols[k], r.getY(), (r.getWidth() - 16.0f) * (kCols[k + 1] - kCols[k]), r.getHeight() }, T.label (P::css (11)), P::col::of (0x9dafbf), juce::Justification::centredLeft);
            return;
        }
        auto bar = r.removeFromTop (open ? r.getHeight() * 0.58f : r.getHeight()).reduced (0, 1);
        g.setGradientFill (juce::ColourGradient (pc (0xff303a47), 0, bar.getY(), pc (0xff25303c), 0, bar.getBottom(), false));
        g.fillRoundedRectangle (bar, 4.0f); g.setColour (pc (0xff455564)); g.drawRoundedRectangle (bar, 4.0f, 1.0f);
        const float h = bar.getHeight() * 0.62f;
        auto put = [&] (const juce::String& s, juce::Rectangle<float> a, float th, juce::Colour c, juce::Justification j) { M::paint::text (g, s, a, T.label (th / T.scale), c, j); };
        auto a = bar.reduced (h * 0.5f, 0);
        juce::Path p; const auto tri = a.removeFromLeft (h).withSizeKeepingCentre (h * 0.5f, h * 0.5f);
        if (open) p.addTriangle (tri.getTopLeft(), tri.getTopRight(), { tri.getCentreX(), tri.getBottom() }); else p.addTriangle (tri.getTopLeft(), tri.getBottomLeft(), { tri.getRight(), tri.getCentreY() });
        g.setColour (T.accent); g.fillPath (p);
        put (meta, a, h * 0.85f, pc (0xffb8c4d6), juce::Justification::centredRight);
        const float w = juce::GlyphArrangement::getStringWidth (T.label (h / T.scale), title) + h;
        put (title, a.removeFromLeft (w), h, T.accent, juce::Justification::centredLeft);
        put (scope, a, h * 0.8f, pc (0xff8795a6), juce::Justification::centredLeft);
        if (! open) return;
        for (int k = 0; k < 9; ++k)
            put (kHeads[k], { r.getX() + 8.0f + (r.getWidth() - 16.0f) * kCols[k], r.getY(), (r.getWidth() - 16.0f) * (kCols[k + 1] - kCols[k]), r.getHeight() }, r.getHeight() * 0.68f, pc (0xff9baec4), juce::Justification::centredLeft);
    }
};

struct ModMatrix::RouteLine : juce::Component
{
    Row at;
    float live = 0;
    juce::Colour colour;
    DockField source { "SOURCE", DockField::Kind::Choice }, dest { "DESTINATION", DockField::Kind::Choice }, polarity { "POLARITY", DockField::Kind::Choice }, trigger { "TRIGGER", DockField::Kind::Choice };
    PixSlider amount { "AMOUNT" };
    PixButton onBtn { "ON", true }, openBtn { "OPEN" }, removeBtn { "REMOVE" };
    juce::Rectangle<float> liveArea;
    RouteLine()
    {
        for (auto* f : { &source, &dest, &polarity, &trigger }) { f->bare = true; addAndMakeVisible (*f); }
        amount.bipolar = true; amount.labelChars = 0; amount.setName ("AMOUNT"); amount.setLabel (""); amount.defaultValue = 0.5f;
        amount.format = [] (float v) { const int p = juce::roundToInt ((v * 2.0f - 1.0f) * 100.0f); return (p > 0 ? "+" : "") + juce::String (p) + "%"; };
        addAndMakeVisible (amount);
        for (auto* b : { &onBtn, &openBtn, &removeBtn }) { b->setClickingTogglesState (false); b->textScale = 0.75f; b->setName (b->getButtonText()); addAndMakeVisible (*b); }
    }
    void resized() override
    {
        auto r = getLocalBounds().toFloat().reduced (8.0f, modern::live().polar() ? modern::live().s (5) : 1.5f);
        juce::Component* c[] = { &source, &dest, &amount, &polarity, &trigger, &onBtn, nullptr, &openBtn, &removeBtn };
        for (int k = 0; k < 9; ++k)
        {
            const juce::Rectangle<float> a (r.getX() + r.getWidth() * kCols[k], r.getY(), r.getWidth() * (kCols[k + 1] - kCols[k]) - 5.0f, r.getHeight());
            if (c[k] != nullptr) c[k]->setBounds (a.toNearestInt()); else liveArea = a.withSizeKeepingCentre (a.getWidth(), r.getHeight() * 0.3f);
        }
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (pc (0xff1d2530)); g.fillAll();
        g.setColour (pc (0xff303b49)); g.fillRect (0, getHeight() - 1, getWidth(), 1);
        g.setColour (pc (0xff101721)); g.fillRoundedRectangle (liveArea, 2.0f);
        // (what it adds now: from the middle, down or up)
        const float x = liveArea.getCentreX(), w = liveArea.getWidth() * 0.5f * juce::jlimit (-1.0f, 1.0f, live);
        g.setColour (colour); g.fillRect (juce::Rectangle<float> (std::min (x, x + w), liveArea.getY(), std::max (1.0f, std::abs (w)), liveArea.getHeight()));
    }
};

void ModMatrix::lookAndFeelChanged()
{
    search.setTextToShowWhenEmpty ("SEARCH INSTRUMENT, SOURCE OR DESTINATION", pc (0xff8795a6));
    search.setColour (juce::TextEditor::backgroundColourId, pc (0xff141b24));
    search.setColour (juce::TextEditor::textColourId, pc (0xffffffff)); search.applyColourToAllText (pc (0xffffffff));
    search.setColour (juce::TextEditor::outlineColourId, pc (0xff475764));
}

ModMatrix::ModMatrix (PaulaProcessor& p) : proc (p)
{
    setOpaque (true);
    setWantsKeyboardFocus (true);
    getProperties().set ("prvModern", true);
    lookAndFeelChanged();
    search.onTextChange = [this] { refresh (true); };
    search.onEscapeKey = [this] { search.setText ({}); grabKeyboardFocus(); };
    addAndMakeVisible (search);
    filterBox.bare = true;
    filterBox.onClick = [this]
    {
        juce::Component::SafePointer<ModMatrix> safe (this);
        std::vector<MenuItem> v;
        for (auto [n, f] : { std::pair<const char*, Filter> { "ALL BANKS", Filter::All }, { "INSTRUMENTS", Filter::Instruments }, { "MIXER", Filter::Mixer }, { "LEGACY", Filter::Legacy } })
            v.push_back ({ n, [safe, f = f] { if (safe) safe->setFilter (f); } });
        showMenu ("SHOW", std::move (v));
    };
    addAndMakeVisible (filterBox);
    for (auto* b : { &addBtn, &expandBtn, &collapseBtn, &songBtn, &closeBtn }) { b->setClickingTogglesState (false); addAndMakeVisible (*b); }
    addBtn.onClick = [this] { addRouteMenu(); };
    expandBtn.onClick = [this] { setAllOpen (true); };
    collapseBtn.onClick = [this] { setAllOpen (false); };
    songBtn.setTooltip ("THE SONG'S 32 OLDER MODULATORS: FOLLOWER, STEPPER, RANDOM, MSEG, MACRO, KEY, VELOCITY");
    songBtn.onClick = [this] { if (onSongModulators) onSongModulators(); };
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    view.setViewedComponent (&list, false);
    view.setScrollBarsShown (true, false);
    addAndMakeVisible (view);
}
ModMatrix::~ModMatrix() = default;

void ModMatrix::later (std::function<void()> f)
{
    juce::Component::SafePointer<ModMatrix> safe (this);
    juce::MessageManager::callAsync ([safe, f] { if (safe) { f(); safe->refresh(); } });
}

juce::String ModMatrix::songKey() const
{
    juce::String k;
    auto one = [&] (const Modulator& m, int b, int s)
    {
        for (int r = 0; r < kModRoutes; ++r)
            if (const auto& rt = m.route[r]; rt.valid())
                k << b << "." << s << "." << r << ":" << rt.target << "," << rt.param << "," << (int) (rt.amount * 1000.0f) << (rt.off ? "o" : "") << (rt.missing ? "m" : "") << (m.x.bypass ? "b" : "") << (m.x.unipolar ? "u" : "")
                  << (int) m.x.trig << "/" << m.x.notesInstr << "/" << (int) (m.p[5] * 100) << (int) (m.p[2] * 10) << (int) (m.p[3] * 10) << (int) (m.p[4] * 100) << rt.name.c_str() << ";";
    };
    for (int b = 0; b < kAllBanks; ++b) if (const auto* bk = bankOf (proc.song, b)) for (int s = 0; s < kBankSources; ++s) one (bk->src[s], b, s);
    for (int m = 0; m < kMods; ++m) if (proc.song.mixer.mods.mod[m].on()) one (proc.song.mixer.mods.mod[m], kPool, m);
    return k;
}

void ModMatrix::refresh (bool force)
{
    const auto k = songKey();
    if (! force && k == key) return;
    // (an amount being dragged: the row stays under the mouse, its value is already there)
    if (! force && juce::Component::isMouseButtonDownAnywhere()) return;
    key = k;
    rebuild();
}

void ModMatrix::rebuild()
{
    const int top = view.getViewPositionY();
    items.clear(); groups.clear();
    const auto q = search.getText().trim().toUpperCase();
    int banks = 0, routes = 0;
    juce::Component::SafePointer<ModMatrix> safe (this);
    auto group = [&] (int bank)
    {
        const bool pool = bank == kPool;
        const auto* bk = pool ? nullptr : bankOf (proc.song, bank);
        if (! pool && bk == nullptr) return;
        const juce::String title = pool ? juce::String ("SONG MODULATORS (LEGACY)") : bankName (proc.song, bank);
        std::vector<Row> rows; int all = 0; std::set<int> sources;
        for (int s = 0; s < (pool ? kMods : kBankSources); ++s)
        {
            const auto& m = pool ? proc.song.mixer.mods.mod[s] : bk->src[s];
            if (! m.on()) continue;
            for (int r = 0; r < kModRoutes; ++r)
                if (m.route[r].valid())
                {
                    ++all; sources.insert (s);
                    const auto words = title + " " + (pool ? "MOD " + juce::String (s + 1) : bankSourceName (s)) + " " + juce::String (m.route[r].name).toUpperCase();
                    if (q.isEmpty() || words.contains (q)) rows.push_back ({ bank, s, r });
                }
        }
        if (all == 0) return;
        ++banks; routes += all;
        const bool legacy = pool || bank == kMixerBank;
        if ((filter == Filter::Instruments && (pool || bank >= kMixInstruments)) || (filter == Filter::Mixer && ! isMixerBank (bank)) || (filter == Filter::Legacy && ! legacy) || rows.empty()) return;
        groups.push_back (bank);
        const bool open = q.isNotEmpty() || folded.count (bank) == 0;
        auto head = std::make_unique<GroupHead> (bank, open);
        head->title = title;
        head->scope = pool ? "THE OLDER 32: EDITED ON SONG MODULATORS" : bank < kMixInstruments ? "EDIT / PARAMS / FX 1-4" : bank == kMixerBank ? "KEPT FROM PW.5: NOTHING NEW IS MAPPED HERE" : "ITS STRIP AND INSERTS";
        head->meta = juce::String ((int) sources.size()) + (sources.size() == 1 ? " SOURCE  " : " SOURCES  ") + juce::String (all) + (all == 1 ? " ROUTE" : " ROUTES");
        head->onToggle = [safe, bank, open] { if (safe) safe->setOpen (bank, ! open); };
        items.push_back (std::move (head));
        if (! open) return;
        for (const auto& at : rows)
        {
            const auto& m = pool ? proc.song.mixer.mods.mod[at.source] : bk->src[at.source];
            const auto& rt = m.route[at.route];
            auto ln = std::make_unique<RouteLine>();
            ln->at = at;
            ln->colour = pool ? pc (0xffc9b9a1) : bankSourceColour (at.source);
            ln->source.setText (pool ? "MOD " + juce::String (at.source + 1) + " " + juce::String (modSourceName (m.source)) : bankSourceName (at.source));
            ln->source.textColour = ln->colour;
            ln->dest.setText (juce::String (rt.name).toUpperCase() + (rt.missing ? " (MISSING: KEPT)" : ""));
            ln->amount.setValue ((rt.amount + 1.0f) * 0.5f);
            ln->polarity.setText (m.source == ModSource::Env || ! modBipolar (m) ? "UNIPOLAR" : "BIPOLAR");
            const bool lfo = ! pool && m.source == ModSource::Lfo;
            ln->polarity.setEnabled (lfo);
            ln->trigger.setEnabled (! pool);
            {
                const auto t = pool ? ModTrig::AsBefore : effectiveTrigger (m, bank);
                juce::String w = pool ? juce::String ("-") : triggerName (t);
                if (t == ModTrig::Track) { const int tr = modNotesFrom (m); w = tr < 0 ? juce::String ("ANY TRACK") : "TRACK " + juce::String (tr + 1); }
                if (t == ModTrig::Instrument && m.x.notesInstr >= 0) w = "INSTR " + juce::String::toHexString (m.x.notesInstr + 1).paddedLeft ('0', 2).toUpperCase();
                ln->trigger.setText (w);
            }
            const bool isOn = pool ? ! m.x.bypass : ! rt.off && ! m.x.bypass;
            ln->onBtn.setToggleState (isOn, juce::dontSendNotification);
            if (pool)
            {
                ln->source.setEnabled (false); ln->dest.setEnabled (false);
                const int mi = at.source, r = at.route, tg = rt.target, pm = rt.param; const juce::String nm (rt.name);
                ln->amount.onChange = [safe, mi, r] (float v) { if (safe && safe->editPool) safe->editPool ("MOD " + juce::String (mi + 1) + " AMOUNT", true, [mi, r, v] (MixerSettings& ms) { ms.mods.mod[mi].route[r].amount = v * 2.0f - 1.0f; }); };
                ln->onBtn.setTooltip ("THE WHOLE MODULATOR (ITS BYPASS)");
                ln->onBtn.onClick = [safe, mi, isOn] { if (safe) safe->later ([safe, mi, isOn] { if (safe->editPool) safe->editPool ("MOD " + juce::String (mi + 1) + (isOn ? " OFF" : " ON"), false, [mi, isOn] (MixerSettings& ms) { ms.mods.mod[mi].x.bypass = isOn; }); }); };
                ln->removeBtn.onClick = [safe, mi, r, tg, pm, nm]
                {
                    if (safe) safe->later ([safe, mi, r, tg, pm, nm]
                    {
                        if (safe->editPool) safe->editPool ("MOD " + juce::String (mi + 1) + " REMOVE " + nm, false, [mi, r] (MixerSettings& ms) { ms.mods.mod[mi].route[r] = ModRoute {}; });
                        safe->say ("MOD " + juce::String (mi + 1) + " NO LONGER MOVES " + nm + stillMovedBy (safe->proc.song, tg, pm));
                    });
                };
            }
            else
            {
                const Row w = at; const int tg = rt.target, pm = rt.param; const juce::String nm (rt.name);
                ln->source.onClick = [safe, w, tg, pm, nm]
                {
                    std::vector<MenuItem> v;
                    for (int k = 0; k < kBankSources; ++k)
                        v.push_back ({ bankSourceName (k), [safe, w, k, tg, pm, nm] { if (safe) safe->later ([safe, w, k, tg, pm, nm] { juce::String said; moveBankRoute (safe->proc, w.bank, w.source, w.route, k, tg, pm, nm, &said); if (said.isNotEmpty()) safe->say (said); }); } });
                    showMenu ("WHICH SOURCE MOVES " + nm + "?", std::move (v));
                };
                ln->dest.setEnabled (bank != kMixerBank && ! isModModTarget (tg));
                ln->dest.onClick = [safe, w]
                {
                    if (! safe) return;
                    std::vector<MenuItem> v;
                    for (const auto& t : bankTargets (safe->proc, w.bank))
                        v.push_back ({ t.name, [safe, w, t] { if (safe) safe->later ([safe, w, t] { juce::String said; moveBankRoute (safe->proc, w.bank, w.source, w.route, w.source, t.target, t.param, t.name, &said); if (said.isNotEmpty()) safe->say (said); }); } });
                    showMenu (bankSourceName (w.source) + " MOVES", std::move (v));
                };
                ln->amount.onChange = [safe, w] (float v) { if (! safe) return; juce::String said; setBankRouteAmount (safe->proc, w.bank, w.source, w.route, v * 2.0f - 1.0f, true, &said); safe->say (said); };
                ln->polarity.onClick = [safe, w]
                {
                    std::vector<MenuItem> v;
                    for (bool u : { false, true }) v.push_back ({ u ? "UNIPOLAR" : "BIPOLAR", [safe, w, u] { if (safe) safe->later ([safe, w, u] { editBankSource (safe->proc, w.bank, w.source, u ? "UNIPOLAR" : "BIPOLAR", false, [u] (Modulator& x) { x.x.unipolar = u; }); }); } });
                    showMenu (bankSourceName (w.source) + ": POLARITY (ALL ITS ROUTES)", std::move (v));
                };
                ln->trigger.onClick = [safe, w, lfo]
                {
                    std::vector<MenuItem> v;
                    for (auto t : { ModTrig::Free, ModTrig::Song, ModTrig::Track, ModTrig::Instrument, ModTrig::Manual })
                        if (lfo || (t != ModTrig::Free && t != ModTrig::Song))
                            v.push_back ({ triggerName (t), [safe, w, t] { if (safe) safe->later ([safe, w, t] { editBankSource (safe->proc, w.bank, w.source, "TRIGGER " + triggerName (t), false, [t] (Modulator& x) { x.x.trig = t; }); }); } });
                    v.push_back ({ "ITS OTHER SETTINGS (OPEN)", [safe, w] { if (safe && safe->onOpenRoute) safe->onOpenRoute (w.bank, w.source, w.route); } });
                    showMenu (bankSourceName (w.source) + ": TRIGGER (ALL ITS ROUTES)", std::move (v));
                };
                ln->onBtn.onClick = [safe, w, off = rt.off, byp = m.x.bypass]
                {
                    if (safe) safe->later ([safe, w, off, byp]
                    {
                        if (byp) { safe->say (bankSourceName (w.source) + " ITSELF IS OFF: SOURCE ON IN ITS DOCK (OPEN)"); if (! off) return; }
                        juce::String said; switchBankRoute (safe->proc, w.bank, w.source, w.route, off, &said); if (! byp) safe->say (said);
                    });
                };
                ln->removeBtn.onClick = [safe, w, tg, pm] { if (safe) safe->later ([safe, w, tg, pm] { juce::String said; unmapBankSource (safe->proc, w.bank, w.source, tg, pm, &said); safe->say (said); }); };
            }
            ln->openBtn.onClick = [safe, at] { if (safe && safe->onOpenRoute) safe->onOpenRoute (at.bank, at.source, at.route); };
            items.push_back (std::move (ln));
        }
    };
    for (int i = 0; i < kMixInstruments; ++i) group (i);
    for (int c = kChanBank0; c < kAllBanks; ++c) group (c);
    group (kMixerBank);
    group (kPool);
    counts = juce::String (banks) + (banks == 1 ? " ACTIVE BANK  " : " ACTIVE BANKS  ") + juce::String (routes) + (routes == 1 ? " ROUTE" : " ROUTES");
    filterBox.setText (filter == Filter::All ? "ALL BANKS" : filter == Filter::Instruments ? "INSTRUMENTS" : filter == Filter::Mixer ? "MIXER" : "LEGACY");
    for (auto& i : items) list.addAndMakeVisible (*i);
    resized();
    view.setViewPosition (0, top);
    repaint();
}

void ModMatrix::tick()
{
    refresh();
    const auto* bm = proc.player.mixer().bankMods.get();
    const auto& pm = proc.player.mixer().mods;
    const bool run = modulationEngineRuns (proc);
    for (auto& i : items)
        if (auto* l = dynamic_cast<RouteLine*> (i.get()))
        {
            const bool pool = l->at.bank == kPool;
            const auto* bk = pool ? nullptr : bankOf (proc.song, l->at.bank);
            float v = 0;
            if (run && pool) { const auto& m = proc.song.mixer.mods.mod[l->at.source]; if (! m.x.bypass) v = pm.uiOut[l->at.source].load (std::memory_order_relaxed) * m.route[l->at.route].amount; }
            else if (run && bk != nullptr && bm != nullptr && ! bk->src[l->at.source].x.bypass && ! bk->src[l->at.source].route[l->at.route].off)
                v = bm->uiOut[modBankSlot (l->at.bank, l->at.source)].load (std::memory_order_relaxed) * bk->src[l->at.source].route[l->at.route].amount;
            if (std::abs (v - l->live) > 0.01f) { l->live = v; l->repaint (l->liveArea.toNearestInt().expanded (1)); }
        }
}

void ModMatrix::setSearch (const juce::String& s) { search.setText (s, juce::dontSendNotification); refresh (true); }
void ModMatrix::setFilter (Filter f) { filter = f; refresh (true); }
void ModMatrix::setOpen (int bank, bool on) { if (on) folded.erase (bank); else folded.insert (bank); refresh (true); }
void ModMatrix::setAllOpen (bool on) { folded.clear(); if (! on) for (int b = 0; b <= kPool; ++b) folded.insert (b); search.setText ({}, juce::dontSendNotification); refresh (true); }
void ModMatrix::showBank (int bank)
{
    folded.erase (bank); filter = Filter::All; search.setText ({}, juce::dontSendNotification);
    refresh (true);
    for (auto& i : items) if (auto* h = dynamic_cast<GroupHead*> (i.get()); h != nullptr && h->bank == bank) view.setViewPosition (0, h->getY());
}

void ModMatrix::addRouteMenu()
{
    // three short lists: whose bank, which source, what it moves
    juce::Component::SafePointer<ModMatrix> safe (this);
    std::vector<MenuItem> v;
    auto bank = [&] (int b)
    {
        v.push_back ({ bankName (proc.song, b), [safe, b]
        {
            std::vector<MenuItem> s;
            for (int k = 0; k < kBankSources; ++k)
                s.push_back ({ bankSourceName (k), [safe, b, k]
                {
                    if (! safe) return;
                    std::vector<MenuItem> d;
                    for (const auto& t : bankTargets (safe->proc, b))
                        d.push_back ({ t.name, [safe, b, k, t] { if (safe) safe->later ([safe, b, k, t] { juce::String said; mapBankSource (safe->proc, b, k, t.target, t.param, 0.35f, t.name, &said); safe->say (said); safe->folded.erase (b); }); } });
                    showMenu (bankSourceName (k) + " MOVES", std::move (d));
                } });
            showMenu ("WHICH SOURCE?", std::move (s));
        } });
    };
    for (int i = 0; i < kMixInstruments; ++i) if (const auto& in = proc.song.instruments[(size_t) i]; in.hasData() || in.isPlugin()) bank (i);
    for (int c = 0; c < kChanBanks; ++c) if (c >= kChanBankGroup || c < std::clamp (proc.song.numTracks, 1, kMixTracks)) bank (kChanBank0 + c);
    showMenu ("ADD A ROUTE: WHOSE MODULATION?", std::move (v));
}

std::vector<ModMatrix::Row> ModMatrix::rowsShown() const { std::vector<Row> r; for (const auto& i : items) if (auto* l = dynamic_cast<RouteLine*> (i.get())) r.push_back (l->at); return r; }
juce::Component* ModMatrix::rowControl (int row, const juce::String& name) const
{
    int n = 0;
    for (const auto& i : items) if (auto* l = dynamic_cast<RouteLine*> (i.get())) if (n++ == row) for (auto* c : l->getChildren()) if (c->getName() == name) return c;
    return nullptr;
}

bool ModMatrix::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { if (onClose) onClose(); return true; }
    if (k == juce::KeyPress::upKey || k == juce::KeyPress::downKey) { view.setViewPosition (0, view.getViewPositionY() + (k == juce::KeyPress::upKey ? -1 : 1) * juce::roundToInt (Theme::px * 10.0f)); return true; }
    return false;
}

void ModMatrix::resized()
{
    if (const auto& T = modern::live(); T.polar())
    {
        // (PW.7) the approved MODULATION MATRIX: its heading and keys, then one module that holds every bank with a route
        namespace P = modern::polar; P::Page page (T, getLocalBounds());
        for (auto* b : { &closeBtn, &expandBtn, &collapseBtn, &songBtn }) { b->textScale = 1.0f; page.key (*b); }
        titleArea = page.title(); auto a = page.r; polarBox = a.toFloat(); a = a.reduced (T.si (9), T.si (8));
        auto bar = a.removeFromTop (T.si (31)); a.removeFromTop (T.si (7));
        addBtn.textScale = 1.0f; addBtn.setBounds (bar.removeFromRight (P::keyW (T, addBtn.getButtonText()))); bar.removeFromRight (T.si (8));
        countArea = bar.removeFromRight (T.si (190)).toFloat(); bar.removeFromRight (T.si (8));
        filterBox.setBounds (bar.removeFromRight (T.si (150))); bar.removeFromRight (T.si (7));
        search.setBounds (bar); P::searchBox (search, T, "SEARCH INSTRUMENT, SOURCE OR DESTINATION");
        view.setBounds (a); const int w = view.getWidth() - view.getScrollBarThickness() - 2; int y = 0;
        for (auto& i : items)
        {
            auto* h = dynamic_cast<GroupHead*> (i.get()); if (h != nullptr && y > 0) y += T.si (8);
            const int hh = h == nullptr ? T.si (39) : h->open ? T.si (33 + 25) : T.si (33); i->setBounds (0, y, w, hh); y += hh;
            for (auto* c : i->getChildren()) if (auto* b = dynamic_cast<PixButton*> (c)) { b->textScale = 1.0f; b->getProperties().set ("prvTextH", T.s (P::css (12))); }
        }
        list.setSize (std::max (1, w), std::max (1, y));
        return;
    }
    const float px = Theme::px;
    auto r = getLocalBounds().toFloat().reduced (px * 2.0f);
    auto top = r.removeFromTop (px * 10.0f);
    closeBtn.setBounds (top.removeFromRight (px * 26.0f).toNearestInt()); top.removeFromRight (px);
    collapseBtn.setBounds (top.removeFromRight (px * 40.0f).toNearestInt()); top.removeFromRight (px);
    expandBtn.setBounds (top.removeFromRight (px * 36.0f).toNearestInt()); top.removeFromRight (px);
    songBtn.setBounds (top.removeFromRight (px * 52.0f).toNearestInt());
    titleArea = top;
    for (auto* b : { &closeBtn, &collapseBtn, &expandBtn, &songBtn }) fitKeyText (*b);
    r.removeFromTop (px * 1.5f);
    auto bar = r.removeFromTop (px * 10.0f);
    addBtn.setBounds (bar.removeFromRight (px * 42.0f).toNearestInt());
    fitKeyText (addBtn);
    search.setBounds (bar.removeFromLeft (std::min (px * 130.0f, bar.getWidth() * 0.42f)).toNearestInt());
    search.applyFontToAllText (modern::live().label (10.0f).withHeight (px * 6.4f));
    bar.removeFromLeft (px * 1.5f);
    filterBox.setBounds (bar.removeFromLeft (px * 46.0f).toNearestInt());
    countArea = bar.withTrimmedLeft (px * 3.0f);
    r.removeFromTop (px * 1.5f);
    view.setBounds (r.toNearestInt());
    const int w = view.getWidth() - view.getScrollBarThickness() - 2, line = juce::roundToInt (px * 10.5f);
    int y = 0;
    for (auto& i : items)
    {
        auto* h = dynamic_cast<GroupHead*> (i.get());
        if (h != nullptr && y > 0) y += juce::roundToInt (px * 2.0f);
        const int hh = h == nullptr ? line : h->open ? juce::roundToInt (px * 18.0f) : juce::roundToInt (px * 10.5f);
        i->setBounds (0, y, w, hh); y += hh;
        for (auto* c : i->getChildren()) if (auto* b = dynamic_cast<PixButton*> (c)) fitKeyText (*b, 0.72f);   // (OPEN, REMOVE: whole at every size)
    }
    list.setSize (std::max (1, w), std::max (1, y));
}

void ModMatrix::paint (juce::Graphics& g)
{
    namespace M = modern; const auto& T = M::live(); const float px = Theme::px;
    g.fillAll (pc (0xff151921));
    if (T.polar())
    {
        namespace P = M::polar; P::pageTitle (g, titleArea, T, "MODULATION MATRIX", "SOURCE / DESTINATION / DEPTH");
        g.setColour (P::col::of (0x202833)); g.fillRoundedRectangle (polarBox, T.s (4)); g.setColour (P::col::of (0x3b5968)); g.drawRoundedRectangle (polarBox.reduced (0.5f), T.s (4), 1.0f);
        M::paint::text (g, counts, countArea, T.label (P::css (13)), P::col::of (0x65cbe8), juce::Justification::centredRight);
    }
    else
    {
    M::paint::text (g, "PROJECT MODULATION", titleArea, T.label (px * 7.4f / T.scale), T.accent, juce::Justification::centredLeft);
    M::paint::text (g, counts, countArea, T.label (px * 6.0f / T.scale), pc (0xff9daab9), juce::Justification::centredLeft);
    }
    if (items.empty())
    {
        g.setColour (pc (0xffa6b2c3)); g.setFont (T.label (px * 7.0f / T.scale));
        g.drawFittedText (search.getText().isNotEmpty() || filter != Filter::All ? "NO MATCHING ROUTES" : "NOTHING IS MODULATED YET: DRAG A SOURCE'S TAB ONTO A CONTROL, RIGHT-CLICK A CONTROL, OR + ADD ROUTE", view.getBounds(), juce::Justification::centred, 2);
    }
}
} // namespace prv::ui
