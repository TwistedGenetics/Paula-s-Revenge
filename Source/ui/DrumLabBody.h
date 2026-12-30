// Paula's Revenge - TWISTED DRUM LAB's page (item 34): what is on it below its top line, laid out and drawn as the approved design. Only DrumLabPage.cpp and its test include this
#pragma once
#include "DrumLabPage.h"
#include "BankEdit.h"
#include "ModDrop.h"
#include "ParamsPage.h"
#include "PluginParamList.h"
#include "RenderJob.h"
#include "../SongFile.h"
#include "../engine/Commands.h"
#include "../engine/SongOps.h"
#include "../project/StorageLocations.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"
#include "../engine/Groove.h"

namespace prv::ui
{
namespace drumlab_ui
{
namespace P = modern::polar;
inline juce::String hex2 (int v) { return juce::String::toHexString (v).toUpperCase().paddedLeft ('0', 2); }
inline juce::Colour laneColour (int l) { return modern::live().trackColour[l % kDrumLanes]; }   // (PW.13: lane 1 wears track 1's colour and so on, as the mixer and the pattern do, whatever the colour scheme)
inline juce::String cmdText (int cmd, int param) { if (cmd == 0 && param == 0) return {}; const char c = cmd < 10 ? (char) ('0' + cmd) : cmd < 36 ? (char) ('A' + cmd - 10) : cmd == kCmdCond ? '?' : '~'; return juce::String::charToString ((juce::juce_wchar) c) + hex2 (param); }
}
using namespace drumlab_ui;

// ---- everything below the page's top line, as tall as the design needs: scrolled when the window is lower
struct DrumLabPage::Body : public juce::Component
{
    DrumLabPage& o; PaulaProcessor& proc;
    juce::Rectangle<float> pPat, pSteps, pLane, pStep, pExp, grid, table; float rowH = 34, nameW = 262;
    PixButton bank[kDrumPatterns] { PixButton ("1"), PixButton ("2"), PixButton ("3"), PixButton ("4"), PixButton ("5"), PixButton ("6"), PixButton ("7"), PixButton ("8") };
    PixButton change { "CHANGE AT THE NEXT BAR" }, bars[4] { PixButton ("1 BAR"), PixButton ("2 BARS"), PixButton ("4 BARS"), PixButton ("8 BARS") }, copy { "COPY PATTERN" }, paste { "PASTE PATTERN" }, clear { "CLEAR PATTERN" }, copyBar { "COPY BAR" }, pasteBar { "PASTE BAR" }, clearBar { "CLEAR BAR" }, more { "MORE" }, drag { "DRAG TO THE TRACKER" }, groove { "FOLLOW SONG GROOVE" };
    PixButton bar[kDrumMaxBars] { PixButton ("BAR 1"), PixButton ("BAR 2"), PixButton ("BAR 3"), PixButton ("BAR 4"), PixButton ("BAR 5"), PixButton ("BAR 6"), PixButton ("BAR 7"), PixButton ("BAR 8") }, follow { "FOLLOW" }, show { "SHOW 16 LANES" };
    PixButton browse { "BROWSE SAMPLES" }, from { "FROM AN INSTRUMENT" }, hear { "HEAR" }, tab[3] { PixButton ("SOUND"), PixButton ("LOOP AND EQ"), PixButton ("EFFECTS") }, modulation { "MODULATION" }, loopOn { "LOOP" }, ping { "PING-PONG" }, eqOn { "EQ" }, plugWindow { "OPEN ITS WINDOW" }, slot[kInstInserts] { PixButton ("1 EMPTY"), PixButton ("2 EMPTY"), PixButton ("3 EMPTY"), PixButton ("4 EMPTY") }, command { "NO COMMAND" }, over { "ROLL INSIDE ITS STEP" }, shape { "FLAT" }, role { "ROLE" }, toTracker { "TO TRACKER" }, asAudio { "AS AUDIO" };
    PixButton how { "EACH LANE ITS OWN TRACK" }, addTracks { "ADD TRACKS" }, longer { "LENGTHEN THE BLOCK" }, agree { "AGREE" }, go { "EXPORT" }, what { "ONE LOOP OF THE WHOLE PATTERN" }, tails { "KEEP THE EFFECT TAILS" };
    PluginParamList plugList { proc };   // (a plug-in on the lane: its five dials)
    static constexpr int kDials = 14; static_assert (kDials >= kDrumParams && kDials >= kFxParams); std::unique_ptr<PixSlider> dial[kDials]; static constexpr int kStepDials = 6; std::unique_ptr<PixSlider> step[kStepDials];
    DrumExportPlan plan; int shownLanes() const { return o.all16 ? 16 : 8; }

    explicit Body (DrumLabPage& p) : o (p), proc (p.proc)
    {
        setWantsKeyboardFocus (false);
        auto add = [this] (PixButton& b) { b.getProperties().set ("prvModern", true); b.setWantsKeyboardFocus (false); b.setMouseClickGrabsKeyboardFocus (false); b.setClickingTogglesState (false); addAndMakeVisible (b); };
        for (int k = 0; k < kDrumPatterns; ++k) { add (bank[k]); bank[k].onClick = [this, k] { o.showPattern (k); }; }
        for (int k = 0; k < 4; ++k) { add (bars[k]); bars[k].onClick = [this, k] { setBars (1 << k); }; }
        for (int k = 0; k < kDrumMaxBars; ++k) { add (bar[k]); bar[k].onClick = [this, k] { o.page = k; o.follow = false; o.refresh(); }; }
        for (auto* b : { &copyBar, &pasteBar, &clearBar, &change, &copy, &paste, &clear, &more, &drag, &groove, &follow, &show, &browse, &from, &hear, &command, &over, &shape, &role, &toTracker, &asAudio, &how, &addTracks, &longer, &agree, &go, &what, &tails }) add (*b);
        for (int k = 0; k < 3; ++k) { add (tab[k]); tab[k].onClick = [this, k] { o.tab = k; o.refresh(); }; }
        addChildComponent (plugList); for (int k = 0; k < kHostDials; ++k) plugList.dial (k).wheelScrollsPage = true; plugList.onStatus = [this] (const juce::String& w) { o.say (w); }; plugList.onOpenWindow = [this] { openPlugin(); }; plugList.onAutomate = [this] (int t, int p) { if (o.onAutomate) o.onAutomate (t, p); };
        for (auto* b : { &loopOn, &ping, &eqOn, &modulation, &plugWindow }) add (*b); plugWindow.onClick = [this] { openPlugin(); };
        modulation.onClick = [this] { o.modulationOpen = ! o.modulationOpen; if (o.onModulation) o.onModulation(); };
        for (int k = 0; k < kInstInserts; ++k) { add (slot[k]); slot[k].onClick = [this, k] { if (o.kit() == nullptr) return; if (o.kit()->song.mixer.inst[o.lane][k].type != FxType::None && o.fxSlot != k) { o.fxSlot = k; o.refresh(); } else fxMenu (k); }; }
        loopOn.onClick = [this] { const int l = o.lane; o.edit ("DRUM LAB: LANE LOOP", false, [l] (DrumKit& q) { auto& x = q.song.instruments[(size_t) l]; if (x.isLooped()) { x.loopLength = 0; return; } if (x.loopStart > x.rangeEnd() - 4) x.loopStart = 0; x.loopLength = std::max (0, x.rangeEnd() - x.loopStart); }); };
        ping.onClick = [this] { const int l = o.lane; o.edit ("DRUM LAB: PING-PONG LOOP", false, [l] (DrumKit& q) { auto& x = q.song.instruments[(size_t) l]; x.pingPong = ! x.pingPong; }); };
        eqOn.onClick = [this] { const int l = o.lane; o.edit ("DRUM LAB: LANE EQ", false, [l] (DrumKit& q) { auto& e = q.song.instruments[(size_t) l].eq; if (e.bandsUsed()) e.bypass = ! e.bypass; else startDrumEq (e); }); };
        change.onClick = [this] { juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m; const char* n[] = { "CHANGE AT ONCE", "CHANGE AT THE NEXT BAR", "CHANGE AT THE PATTERN'S END" }; for (int k = 0; k < 3; ++k) m.push_back ({ n[k], [s, k] { if (s) s->o.edit ("DRUM LAB: WHEN PATTERNS CHANGE", false, [k] (DrumKit& q) { q.change = (DrumChange) k; }); } }); showMenu ("WHEN A PATTERN TAKES OVER FROM ANOTHER", std::move (m)); };
        copy.onClick = [this] { if (auto* q = o.kit()) { o.clip = q->pattern[(size_t) o.pat]; o.haveClip = true; o.say ("PATTERN " + juce::String (o.pat + 1) + " COPIED"); o.refresh(); } };
        paste.onClick = [this] { if (o.haveClip) o.edit ("DRUM LAB: PASTE PATTERN", false, [this] (DrumKit& q) { q.pattern[(size_t) o.pat] = o.clip; q.compile (o.pat); }); };
        clear.onClick = [this] { o.edit ("DRUM LAB: CLEAR PATTERN", false, [this] (DrumKit& q) { auto& t = q.pattern[(size_t) o.pat]; std::fill (t.steps.begin(), t.steps.end(), DrumStep {}); q.compile (o.pat); }); };
        copyBar.onClick = [this] { o.copyBar(); }; pasteBar.onClick = [this] { o.pasteBar(); }; clearBar.onClick = [this] { o.clearBar(); };
        more.onClick = [this] { o.patternMenu(); };
        drag.onClick = [this] { if (o.onInsertAtCursor) o.onInsertAtCursor (o.pat); };
        drag.addMouseListener (&dragger, false); for (auto& b : bank) b.addMouseListener (&dragger, false);
        // (PW.13, owner 30 Dec 2026) the song's own: every step where the tracker's GROOVE would put it; off, straight as ever. The song's switch, not the kit's
        groove.onClick = [this]
        {
            if (o.kit() == nullptr) return; const bool on = ! proc.song.drumLabGroove; proc.history.settings ("DRUM LAB: FOLLOW SONG GROOVE"); proc.withLock ([&] { proc.song.drumLabGroove = on; }); o.refresh();
            o.say (! on ? juce::String ("DRUM LAB: STRAIGHT, THE SONG'S GROOVE LEAVES ITS STEPS ALONE") : proc.song.grooveKind == 0 ? juce::String ("DRUM LAB: FOLLOWS THE SONG'S GROOVE - WHICH IS OFF NOW (GROOVE, UNDER MORE)") : "DRUM LAB: FOLLOWS THE SONG'S GROOVE, " + juce::String (prv::grooveName ((prv::GrooveKind) proc.song.grooveKind)) + " " + juce::String (proc.song.grooveAmount) + "%");
        };
        follow.onClick = [this] { o.follow = ! o.follow; o.refresh(); };
        show.onClick = [this] { o.all16 = ! o.all16; o.resized(); o.refresh(); };
        browse.onClick = [this] { if (o.onBrowse) o.onBrowse (o.lane); };
        from.onClick = [this] { pickInstrument(); };
        hear.onClick = [this] { o.hear (o.lane); };
        command.onClick = [this] { o.commandMenu(); }; over.onClick = [this] { overMenu(); }; shape.onClick = [this] { shapeMenu(); }; role.onClick = [this] { roleMenu (o.lane); };
        toTracker.onClick = [this] { o.exportAudio = false; o.refresh(); }; asAudio.onClick = [this] { o.exportAudio = true; o.refresh(); };
        how.onClick = [this] { juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m; for (auto h : { DrumExport::SeparateTracks, DrumExport::KickSnare, DrumExport::SingleTrack }) m.push_back ({ howName (h, asked().track), [s, h] { if (s) { s->o.ask.how = h; s->o.ask.allowClose = false; s->o.refresh(); } } }); showMenu ("PATTERN " + juce::String (o.pat + 1) + " TO THE TRACKER", std::move (m)); };
        addTracks.onClick = [this] { o.ask.addTracks = ! o.ask.addTracks; o.refresh(); }; longer.onClick = [this] { o.ask.lengthenBlock = ! o.ask.lengthenBlock; o.refresh(); }; agree.onClick = [this] { o.ask.allowClose = ! o.ask.allowClose; o.refresh(); };
        go.onClick = [this] { if (o.exportAudio) o.askAudio(); else if (plan.ok && o.onExport) o.onExport (asked()); };
        what.onClick = [this] { juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m; for (int k = 0; k < 4; ++k) m.push_back ({ audioName (k), [s, k] { if (s) { s->o.audioWhat = k; s->o.refresh(); } } }); showMenu ("PATTERN " + juce::String (o.pat + 1) + " AS AUDIO", std::move (m)); };
        tails.onClick = [this] { o.tails = ! o.tails; o.refresh(); };
        for (int k = 0; k < kDials; ++k)
        {
            dial[k] = std::make_unique<PixSlider> (""); auto& s = *dial[k]; s.wheelScrollsPage = true; s.rotary = s.knob = s.nameBelow = true; s.getProperties().set ("prvModern", true);
            s.format = [this, k] (float v) { return dialText (k, v); }; s.onChange = [this, k] (float v) { setDial (k, v); }; s.onRightClick = [this, k] { dialMenu (k); };
            s.onRingDrag = [this, k] (float total, bool first) { return canMove (k) ? ringDragBank (proc, autoTarget(), autoParam (k), autoName (k), total, first) : juce::String(); };
            setModTarget (s, [this, k] (juce::Point<float>) { return canMove (k) ? ModTargetRef { autoTarget(), autoParam (k), autoName (k), {} } : ModTargetRef {}; });
            addAndMakeVisible (s);
        }
        static const char* const sn[kStepDials] = { "VELOCITY", "PITCH", "ROLL", "DELAY", "START VEL", "END VEL" };
        for (int k = 0; k < kStepDials; ++k) { step[k] = std::make_unique<PixSlider> (sn[k]); auto& s = *step[k]; s.wheelScrollsPage = true; s.rotary = s.knob = s.nameBelow = true; s.bipolar = k == 1; s.getProperties().set ("prvModern", true); s.defaultValue = k == 0 || k > 3 ? 99.0f / 126 : k == 1 ? 0.5f : 0.0f; s.format = [k] (float v) { const int n = stepValue (k, v); return k == 0 || k > 3 ? juce::String (n) : k == 1 ? (n > 0 ? "+" : "") + juce::String (n) + " ST" : k == 2 ? (n > 1 ? juce::String (n) + " HITS" : juce::String ("OFF")) : n > 0 ? juce::String (n) + (n == 1 ? " TICK" : " TICKS") : juce::String ("ON TIME"); }; s.onChange = [this, k] (float v) { setStep (k, v); }; addAndMakeVisible (s); }
    }
    ~Body() override { drag.removeMouseListener (&dragger); for (auto& b : bank) b.removeMouseListener (&dragger); }
    // a pattern's key (or DRAG TO THE TRACKER) taken out over the app
    struct Dragger : juce::MouseListener
    {
        Body& b; bool going = false; int p = 0; explicit Dragger (Body& x) : b (x) {}
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (! going && e.getDistanceFromDragStart() < 8) return;
            if (! going) { going = true; p = b.o.pat; for (int k = 0; k < kDrumPatterns; ++k) if (e.eventComponent == &b.bank[k]) p = k; }
            if (b.o.onDragPattern) b.o.onDragPattern (p, e.getScreenPosition(), false);
        }
        void mouseUp (const juce::MouseEvent& e) override { if (std::exchange (going, false) && b.o.onDragPattern) b.o.onDragPattern (p, e.getScreenPosition(), true); }
    } dragger { *this };

    static int stepValue (int k, float v) { return k == 0 || k > 3 ? 1 + juce::roundToInt (v * 126) : k == 1 ? juce::roundToInt (v * 48) - 24 : k == 2 ? 1 + juce::roundToInt (v * (kDrumMaxHits - 1)) : juce::roundToInt (v * 5); }
    static juce::String audioName (int k) { static const char* const n[] = { "ONE LOOP INTO A NEW INSTRUMENT", "ONE LOOP AS A WAV FILE", "A STEM (WAV) FOR EACH LANE", "ONLY THE LANES IN SOLO, AS A WAV FILE" }; return n[k]; }
    static juce::String howName (DrumExport h, int track)
    {
        const auto t = juce::String (track + 1); return h == DrumExport::SeparateTracks ? juce::String ("EACH LANE ITS OWN TRACK") : h == DrumExport::KickSnare ? "KICK + SNARE ON TRACK " + t + ", PERCUSSION AFTER IT" : "ALL ON TRACK " + t;
    }
    static juce::String roleName (DrumRole r) { return r == DrumRole::Kick ? "KICK" : r == DrumRole::Snare ? "SNARE" : "PERCUSSION"; }
    void roleMenu (int l)
    {
        juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m; auto* q = o.kit(); if (q == nullptr) return; auto was = q->role[(size_t) l]; DrumKit* k = q; k->role[(size_t) l] = DrumRole::FromName; const auto guess = roleName (k->roleOf (l)); k->role[(size_t) l] = was;
        for (auto r : { DrumRole::Kick, DrumRole::Snare, DrumRole::Percussion, DrumRole::FromName }) m.push_back ({ r == DrumRole::FromName ? "FROM ITS SAMPLE'S NAME (NOW: " + guess + ")" : roleName (r), [s, l, r] { if (s) s->o.edit ("DRUM LAB: LANE ROLE", false, [l, r] (DrumKit& x) { x.role[(size_t) l] = r; }); } });
        showMenu ("LANE " + juce::String (l + 1) + " IS WHAT? (FOR THE KICK + SNARE EXPORT; THE SOUND DOESN'T CHANGE)", std::move (m));
    }
    // the picked step, changed
    void stepEdit (const juce::String& what, std::function<void (DrumStep&)> fn) { o.edit (what, false, [this, fn] (DrumKit& q) { auto& p = q.pattern[(size_t) o.pat]; if (o.selLane < 0 || o.selStep >= p.lines()) return; if (auto& t = p.at (o.selLane, o.selStep); t.on()) fn (t); q.compile (o.pat); }); }
    const DrumStep* picked() const { const auto* q = o.kit(); if (q == nullptr || o.selLane < 0) return nullptr; const auto& p = q->pattern[(size_t) o.pat]; return o.selStep < p.lines() && p.at (o.selLane, o.selStep).on() ? &p.at (o.selLane, o.selStep) : nullptr; }
    void overMenu()
    {
        juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m;
        for (int n : { 1, 2, 3, 4, 6, 8, 12, 16 }) m.push_back ({ n == 1 ? juce::String ("INSIDE ITS OWN STEP (THE HITS CLOSE TOGETHER: A BUZZ)") : "OVER " + juce::String (n) + " STEPS" + (n == 4 ? " (A BEAT)" : n == 8 ? " (HALF A BAR)" : n == 16 ? " (A BAR)" : ""), [s, n] { if (s) s->stepEdit ("DRUM LAB: STEP ROLL LENGTH", [n] (DrumStep& t) { t.over = (uint8_t) n; }); } });
        showMenu ("THE ROLL'S HITS EVENLY... (THE LANE'S NEXT STEP CUTS IT SHORT)", std::move (m));
    }
    // (PW.13) how loud a roll's hits are, from the first to the last
    static juce::String shapeName (const DrumStep& t) { return ! t.shaped() || t.from == t.to ? "FLAT" : t.from < t.to ? "FADE UP" : "FADE DOWN"; }
    void shapeMenu()
    {
        juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m; auto put = [s] (int how) { return [s, how] { if (s) s->stepEdit ("DRUM LAB: ROLL SHAPE", [how] (DrumStep& t) { const int loud = t.vel, soft = std::max (1, loud / 4); if (how == 0) t.shape (0, 0); else if (how == 1) t.shape (soft, loud); else t.shape (loud, soft); }); }; };
        m.push_back ({ "FLAT: EVERY HIT AT THE STEP'S VELOCITY", put (0) }); m.push_back ({ "FADE UP: SOFT TO LOUD", put (1) }); m.push_back ({ "FADE DOWN: LOUD TO SOFT", put (2) });
        showMenu ("THE ROLL'S VELOCITY (THEN SET WHERE IT STARTS AND ENDS WITH THE DIALS)", std::move (m));
    }
    DrumExportAsk asked() const { auto a = o.ask; const auto& st = proc.editorState; a.instrument = st.instrument; a.pattern = o.pat; a.block = proc.song.safeBlock (st.block); a.line = 0; a.track = st.track; return a; }
    Instrument* in() const { auto* q = o.kit(); return q != nullptr ? &q->song.instruments[(size_t) o.lane] : nullptr; }
    void setBars (int n)
    {
        auto* q = o.kit(); if (q == nullptr) return; if (n > q->pattern[(size_t) o.pat].bars) { o.lengthen (n, true); return; } const int lost = q->pattern[(size_t) o.pat].lostBy (n); juce::Component::SafePointer<Body> s (this);
        auto now = [s, n] { if (s) s->o.edit ("DRUM LAB: PATTERN LENGTH", false, [s, n] (DrumKit& k) { k.pattern[(size_t) s->o.pat].setBars (n); k.compile (s->o.pat); }); };
        if (lost == 0) { now(); return; }
        showMenu (juce::String (lost) + (lost == 1 ? " STEP IS" : " STEPS ARE") + " PAST BAR " + juce::String (n) + ": THEY WOULD BE LOST", { { "SHORTEN: THOSE STEPS GO (UNDO BRINGS THEM BACK)", now }, { "CANCEL", [] {} } });
    }
    void pickInstrument()
    {
        std::vector<MenuItem> m; juce::Component::SafePointer<Body> s (this); const int l = o.lane;
        for (int i = 0; i < kMaxInstruments; ++i) if (const auto& x = proc.song.instruments[(size_t) i]; x.hasData() && ! x.isPlugin()) m.push_back ({ hex2 (i + 1) + "  " + juce::String (x.name).toUpperCase(), [s, l, i] { if (s) s->o.copyFrom (l, i); } });
        if (m.empty()) { o.say ("THE SONG HAS NO SAMPLE INSTRUMENTS TO TAKE A SOUND FROM"); return; }
        showMenu ("LANE " + juce::String (l + 1) + ": A COPY OF WHICH INSTRUMENT? (THE INSTRUMENT ITSELF STAYS AS IT IS)", std::move (m));
    }
    // ---- the lane's dials: its instrument's own settings
    FxSlot* fx() const { auto* q = o.kit(); return q != nullptr ? &q->song.mixer.inst[o.lane][o.fxSlot] : nullptr; }
    // which knob a dial is on the tab shown: SOUND the lane's fourteen, LOOP AND EQ nine, EFFECTS the picked effect's own
    juce::String dialName (int k) const
    {
        static const char* const e[] = { "LOOP START", "LOOP LENGTH", "LOW FREQ", "LOW GAIN", "MID FREQ", "MID GAIN", "MID Q", "HIGH FREQ", "HIGH GAIN" };
        if (o.tab == 0) return k < kDrumParams ? juce::String (kDrumParamNames[k]) : juce::String();
        if (o.tab == 1) return k < 9 ? juce::String (e[k]) : juce::String();
        const auto* f = fx(); if (f == nullptr || ! isBuiltinFx (f->type)) return {};
        const auto& ps = fxParams (f->type); return k < (int) ps.size() && ! ps[(size_t) k].hidden && ! ps[(size_t) k].name.empty() ? juce::String (ps[(size_t) k].name) : juce::String();
    }
    static int eqBand (int k) { return k < 4 ? 0 : k < 7 ? 1 : 2; }
    static int eqWhat (int k) { return k < 4 ? k - 2 : k < 7 ? k - 4 : k - 7; }   // 0 FREQ, 1 GAIN, 2 Q
    int knob (int k) const { return o.tab == 0 ? k : o.tab == 2 ? dpFx + o.fxSlot * kFxParams + k : k < 2 ? dpLoopStart + k : dpEq + eqBand (k) * 3 + eqWhat (k); }
    float dialValue (int k) const { const auto* q = o.kit(); return q != nullptr ? drumParam01 (*q, o.lane, knob (k)) : 0.0f; }
    juce::String dialText (int k, float v) const
    {
        auto sg = [] (int n, const char* u) { return (n > 0 ? "+" : "") + juce::String (n) + u; }; auto t = [] (float x) { const float s = ParamsPage::sliderToTime (x); return s < 1.0f ? juce::String (juce::roundToInt (s * 1000)) + " MS" : juce::String (s, 2) + " S"; };
        auto pct = [] (float x) { return juce::String (juce::roundToInt (x * 100)) + "%"; }; auto hz = [] (float x) { const float f = ParamsPage::sliderToCutoff (x); return f >= 1000 ? juce::String (f / 1000, 1) + " KHZ" : juce::String (juce::roundToInt (f)) + " HZ"; };
        if (o.tab == 1) { if (k < 2) return pct (v); const int w = eqWhat (k); return w == 0 ? hz (v) : w == 1 ? (v > 0.506f ? "+" : "") + juce::String (std::abs (v - 0.5f) < 0.006f ? 0.0f : (v * 2 - 1) * kEqMaxDb, 1) + " DB" : juce::String (0.1f * std::pow (100.0f, v), 1); }
        if (o.tab == 2) { const auto* f = fx(); if (f == nullptr || f->type == FxType::None || k >= kFxParams) return {}; float p[kFxParams]; std::copy (f->p, f->p + kFxParams, p); p[k] = v; return juce::String (fxParamText (f->type, k, p)); }
        switch (k)
        {
            case dpPitch: return sg (juce::roundToInt (v * 48) - 24, " ST");
            case dpFine: return juce::String ((float) (juce::roundToInt (v * 16) - 8) * 12.5f, 1) + " CT";
            case dpVolume: return juce::String (juce::roundToInt (v * 64));
            case dpPan: { const int p = juce::roundToInt (v * 200) - 100; return p == 0 ? juce::String ("CENTRE") : (p < 0 ? "L " : "R ") + juce::String (std::abs (p)); }
            case dpCutoff: return hz (v);
            case dpFilterEnv: { const float oc = v * 16 - 8; return (oc > 0.05f ? "+" : "") + juce::String (oc, 1) + " OCT"; }
            case dpDrive: return juce::String (v * 24, 1) + " DB";
            case dpAttack: case dpDecay: case dpRelease: return t (v);
            default: return pct (v);
        }
    }
    void setDial (int k, float v)
    {
        const int l = o.lane, p = knob (k); const auto name = dialName (k); if (name.isEmpty()) return;
        o.edit ("DRUM LAB: LANE " + juce::String (l + 1) + " " + name, true, [v, l, p] (DrumKit& q) { setDrumParam (q, l, p, v); });
    }
    // the song's own modulation and automation, on every knob of a lane (as on every built-in instrument's page)
    int autoTarget() const { return kAutoInstrumentBase + proc.editorState.instrument; }
    int autoParam (int k) const { return o.lane * kDrumLaneParams + knob (k); }
    bool canMove (int k) const { const auto* q = o.kit(); return q != nullptr && proc.editorState.instrument < kMixInstruments && dialName (k).isNotEmpty() && drumParamMoves (*q, o.lane, knob (k)); }
    juce::String autoName (int k) const { const auto* q = o.kit(); return q != nullptr ? "DRUM LAB: " + juce::String (drumParamName (*q, o.lane, knob (k))) : juce::String(); }
    void dialMenu (int k)
    {
        if (! canMove (k)) { if (o.tab == 1 && k < 2) o.say ("SWITCH LOOP ON FIRST"); return; } const int t = autoTarget(), p = autoParam (k); juce::Component::SafePointer<Body> s (this);
        if (const auto* x = in(); x != nullptr && o.tab == 0 && k >= dpCutoff && k <= dpDrive && x->filter == FilterType::Off) o.say ("THIS LANE'S FILTER IS OFF: TURN CUTOFF DOWN A LITTLE FIRST, OR MODULATION HAS NOTHING TO MOVE");
        auto m = bankMenuItems (proc, t, p, autoName (k), [s] (const juce::String& w) { if (s) s->o.say (w); });
        m.push_back ({ "AUTOMATE (DRAW ITS ENVELOPE)", [s, t, p] { if (s && s->o.onAutomate) s->o.onAutomate (t, p); } });
        if (o.automationItems) for (auto& a : o.automationItems (t, p)) m.push_back (std::move (a));
        showMenu ("LANE " + juce::String (o.lane + 1) + " " + dialName (k), std::move (m));
    }
    void dressDials()
    {
        const int i = proc.editorState.instrument; const bool live = modulationMoves (proc, i);
        for (int k = 0; k < kDials; ++k)
        {
            auto& s = *dial[k]; if (! canMove (k)) { s.setMod (-1, -1, -1); continue; }
            dressModKnob (proc, s, autoTarget(), autoParam (k)); const auto br = bankReach (proc, autoTarget(), autoParam (k)); auto at = [&] (float d) { return juce::jlimit (0.0f, 1.0f, s.value + d); };
            if (br.any) s.setMod (at (br.lo), at (br.hi), live ? at (br.now) : -2.0f); else s.setMod (-1, -1, -1);
        }
    }
    // an effect into a lane's insert (or out of it): what moved the old one's knobs goes with it, in the same undo step
    void setFx (int n, std::function<void (FxSlot&)> fn, bool another)
    {
        const int l = o.lane, i = proc.editorState.instrument; o.fxSlot = n; const int moves = another ? laneEffectMoves (proc.song, i, l, n, false) : 0; proc.capturePluginStates();
        if (moves > 0) { proc.history.wholeSong ("DRUM LAB: LANE EFFECT"); proc.withLock ([&] { laneEffectMoves (proc.song, i, l, n, true); fn (o.kit()->song.mixer.inst[l][n]); }); proc.updateMixerEffects(); o.refresh(); o.say (juce::String (moves) + (moves == 1 ? " MODULATION OR ENVELOPE" : " MODULATIONS AND ENVELOPES") + " OF THE OLD EFFECT WENT WITH IT (UNDO BRINGS ALL BACK)"); }
        else o.edit ("DRUM LAB: LANE EFFECT", false, [l, n, fn] (DrumKit& q) { fn (q.song.mixer.inst[l][n]); }, true);
        const auto& f = o.kit()->song.mixer.inst[l][n]; if (another && f.type == FxType::Plugin && proc.lanePluginAt (i, l, n) == nullptr) o.say (juce::String (f.pluginName) + ": " + proc.pluginHost.lastError (f.pluginKey));
    }
    void pluginMenu (int n)
    {
        juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m;
        for (const auto& d : proc.pluginHost.effects()) { const auto key = PluginHost::keyFor (d); const auto name = d.name.toUpperCase().toStdString(); m.push_back ({ d.name.toUpperCase() + "  (" + d.pluginFormatName + ")", [s, n, key, name] { if (s) s->setFx (n, [key, name] (FxSlot& f) { f = FxSlot {}; f.type = FxType::Plugin; f.pluginKey = key; f.pluginName = name; }, true); } }); }
        if (m.empty()) { o.say ("NO PLUG-IN EFFECTS IN THE LIST YET: SCAN FOR THEM ON THE PLUG-INS PAGE"); return; }
        showMenu ("PLUG-IN FOR LANE " + juce::String (o.lane + 1) + ", EFFECT " + juce::String (n + 1), std::move (m));
    }
    void fxMenu (int n)
    {
        juce::Component::SafePointer<Body> s (this); std::vector<MenuItem> m; const auto now = o.kit()->song.mixer.inst[o.lane][n];
        if (now.type != FxType::None) { m.push_back ({ now.bypass ? "SWITCH IT ON" : "BYPASS IT", [s, n] { if (s) s->setFx (n, [] (FxSlot& f) { f.bypass = ! f.bypass; }, false); } }); m.push_back ({ "TAKE IT OUT", [s, n] { if (s) s->setFx (n, [] (FxSlot& f) { f = FxSlot {}; }, true); } }); }
        m.push_back ({ "PLUG-IN (VST3 / AU)...", [s, n] { if (s) s->pluginMenu (n); } });
        for (int t = 1; t < (int) FxType::Count; ++t) if (isBuiltinFx ((FxType) t)) m.push_back ({ juce::String (fxName ((FxType) t)), [s, n, t] { if (s) s->setFx (n, [t] (FxSlot& f) { f = FxSlot {}; initFxSlot (f, (FxType) t); }, true); } });
        showMenu ("LANE " + juce::String (o.lane + 1) + ", EFFECT " + juce::String (n + 1), std::move (m));
    }
    void openPlugin()
    {
        const auto* f = fx(); if (f == nullptr || f->type != FxType::Plugin) return;
        if (auto* p = proc.lanePluginAt (proc.editorState.instrument, o.lane, o.fxSlot)) proc.pluginHost.openEditor (p->instance(), "DRUM LAB LANE " + juce::String (o.lane + 1) + ", EFFECT " + juce::String (o.fxSlot + 1) + ": " + juce::String (f->pluginName));
        else o.say (juce::String (f->pluginName) + ": " + proc.pluginHost.lastError (f->pluginKey));
    }
    void setStep (int k, float v)
    {
        if (o.selLane < 0) return; const int l = o.selLane, s = o.selStep, n = stepValue (k, v); static const char* const nm[] = { "VELOCITY", "PITCH", "ROLL", "DELAY", "ROLL START", "ROLL END" };
        o.edit (juce::String ("DRUM LAB: STEP ") + nm[k], true, [&] (DrumKit& q) { auto& p = q.pattern[(size_t) o.pat]; if (s >= p.lines()) return; auto& t = p.at (l, s); if (! t.on()) return; if (k == 0) t.vel = (uint8_t) n; else if (k == 1) t.pitch = (int8_t) n; else if (k == 2) { t.hits = (uint8_t) n; if (n == 1) t.shape (0, 0); } else if (k == 3) t.late = (uint8_t) n; else if (t.shaped()) t.shape (k == 4 ? n : t.from, k == 5 ? n : t.to); q.compile (o.pat); });
    }

    // ---- the grid
    juce::Rectangle<float> laneRow (int l) const { return { grid.getX(), grid.getY() + (float) l * (rowH + rowGap()), grid.getWidth(), rowH }; }
    float rowGap() const { return modern::live().s (3); }
    juce::Rectangle<float> nameBox (int l) const { return laneRow (l).withWidth (nameW); }
    juce::Rectangle<float> keyBox (int l, int k) const { const float w = modern::live().s (33); auto r = nameBox (l).reduced (0, modern::live().s (3)); return { r.getRight() - (2 - k) * (w + modern::live().s (4)), r.getY(), w, r.getHeight() }; }
    juce::Rectangle<float> cell (int l, int i) const { auto r = laneRow (l); r.removeFromLeft (nameW + modern::live().s (10)); const float g = modern::live().s (3), w = (r.getWidth() - 15 * g) / 16; return { r.getX() + (float) i * (w + g), r.getY(), w, r.getHeight() }; }
    bool cellAt (juce::Point<float> p, int& l, int& s) const { for (int a = 0; a < shownLanes(); ++a) if (laneRow (a).expanded (0, rowGap() / 2).contains (p)) for (int i = 0; i < 16; ++i) if (cell (a, i).expanded (rowGap() / 2).contains (p)) { l = a; s = o.page * 16 + i; return true; } return false; }
    int laneAt (juce::Point<float> p) const { for (int a = 0; a < shownLanes(); ++a) if (laneRow (a).expanded (0, rowGap() / 2).contains (p)) return a; return -1; }
    int dl = -1, ds = -1, dv = 0; bool dhad = false, dmoved = false;
    void mouseDown (const juce::MouseEvent& e) override
    {
        dl = -1; auto* q = o.kit(); if (q == nullptr) return; const auto p = e.position; o.grabKeyboardFocus();
        for (int l = 0; l < shownLanes(); ++l) if (nameBox (l).contains (p))
        {
            for (int k = 0; k < 2; ++k) if (keyBox (l, k).contains (p)) { o.edit (k == 0 ? "DRUM LAB: MUTE" : "DRUM LAB: SOLO", false, [l, k] (DrumKit& x) { (k == 0 ? x.mute : x.solo) ^= (uint16_t) (1 << l); }); return; }
            o.lane = l; o.refresh(); if (e.mods.isPopupMenu()) laneMenu (l); return;
        }
        int l, s; if (! cellAt (p, l, s) || s >= q->pattern[(size_t) o.pat].lines()) return;
        o.lane = o.selLane = l; o.selStep = s; if (e.mods.isPopupMenu()) { o.refresh(); return; }
        dl = l; ds = s; const auto st = q->pattern[(size_t) o.pat].at (l, s); dhad = st.on(); dv = dhad ? st.vel : 100; dmoved = false;
        if (! dhad) put (100); else o.refresh();
    }
    // (PW.12) twice on a lane's name (an empty lane's too) or on its empty waveform: the sample browser, for that lane
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (o.kit() == nullptr || e.mods.isPopupMenu() || ! o.onBrowse) return; const auto p = e.position;
        for (int l = 0; l < shownLanes(); ++l) if (nameBox (l).contains (p) && ! keyBox (l, 0).contains (p) && ! keyBox (l, 1).contains (p)) { o.lane = l; o.refresh(); o.onBrowse (l); return; }
        if (wave.contains (p) && ! o.kit()->laneUsed (o.lane)) o.onBrowse (o.lane);
    }
    void put (int v) { o.edit (v > 0 ? "DRUM LAB: STEP" : "DRUM LAB: STEP OFF", dmoved, [this, v] (DrumKit& q) { auto& t = q.pattern[(size_t) o.pat].at (dl, ds); if (v == 0) t = DrumStep {}; else if (t.shaped()) { const float k = (float) v / (float) std::max (1, (int) t.vel); t.shape (juce::jlimit (1, 127, juce::roundToInt ((float) t.from * k)), juce::jlimit (1, 127, juce::roundToInt ((float) t.to * k))); } else t.vel = (uint8_t) v; q.compile (o.pat); }); }
    void mouseDrag (const juce::MouseEvent& e) override { if (dl < 0) return; const int d = -e.getDistanceFromDragStartY(); if (! dmoved && std::abs (d) < 5) return; if (! dmoved) proc.history.instrument (proc.editorState.instrument, "DRUM LAB: STEP", ! dhad); dmoved = true; put (juce::jlimit (1, 127, dv + juce::roundToInt ((float) d * 1.5f))); }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (dl < 0) return; const auto* q = o.kit(); if (q == nullptr) return;
        if (dhad && ! dmoved) put (0); else if (! proc.player.isPlaying() && ! o.playing) { const auto& t = q->pattern[(size_t) o.pat].at (dl, ds); o.hear (dl, t.vel, t.pitch); }
        dl = -1;
    }
    void laneMenu (int l)
    {
        juce::Component::SafePointer<Body> s (this);
        showMenu ("LANE " + juce::String (l + 1), { { "BROWSE SAMPLES", [s, l] { if (s && s->o.onBrowse) s->o.onBrowse (l); } }, { "A COPY OF AN INSTRUMENT", [s] { if (s) s->pickInstrument(); } }, { "KICK, SNARE OR PERCUSSION...", [s, l] { if (s) s->roleMenu (l); } }, { "CLEAR ITS STEPS IN THIS PATTERN", [s, l] { if (s) s->o.edit ("DRUM LAB: CLEAR LANE", false, [s, l] (DrumKit& q) { auto& p = q.pattern[(size_t) s->o.pat]; for (int i = 0; i < p.lines(); ++i) p.at (l, i) = DrumStep {}; q.compile (s->o.pat); }); } },
                    { "TAKE ITS SAMPLE OUT (ITS STEPS STAY)", [s, l] { if (s) s->o.editWhole ("DRUM LAB: EMPTY LANE", [l] (DrumKit& q) { auto& x = q.song.instruments[(size_t) l]; x = Instrument {}; x.amigaPan = false; q.role[(size_t) l] = DrumRole::FromName; for (auto& f : q.song.mixer.inst[l]) f = FxSlot {}; for (auto& m : q.song.mixer.instMacro[l]) m = InstMacro {}; }); } } });
    }

    // ---- laying out: the design's own order and sizes, one scale
    int layOut (int width)
    {
        const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; const float m = S (12), H = S (36), gap = S (8), w = (float) width; float y = S (4);
        auto row = [&] (std::initializer_list<PixButton*> bs, float& x, float yy) { for (auto* b : bs) { const float bw = (float) P::keyW (T, b->getButtonText(), 14.0f); b->setBounds (juce::Rectangle<float> (x, yy, bw, H).toNearestInt()); x += bw + gap; } };
        auto rightRow = [&] (std::vector<PixButton*> bs, float right, float yy) { float x = right; for (auto it = bs.rbegin(); it != bs.rend(); ++it) { const float bw = (float) P::keyW (T, (*it)->getButtonText(), 14.0f); x -= bw; (*it)->setBounds (juce::Rectangle<float> (x, yy, bw, H).toNearestInt()); x -= gap; } return x; };
        // PATTERNS
        const float headW = P::wordsW (T, "PATTERNS", 17) + S (14); float x = m + headW, y0 = y + m; for (auto& b : bank) { b.setBounds (juce::Rectangle<float> (x, y0, S (50), H).toNearestInt()); x += S (50) + S (6); } row ({ &change }, x, y0);
        const float need = x + P::wordsW (T, "LENGTH", 15); float rx = w - m; std::vector<PixButton*> lens { &bars[0], &bars[1], &bars[2], &bars[3] }; float lw = 0; for (auto* b : lens) lw += (float) P::keyW (T, b->getButtonText(), 14.0f) + gap;
        const bool two = need + lw + S (30) > w; const float y1 = two ? y0 + H + gap : y0; const float left = rightRow (lens, rx, y1); lengthAt = { left - P::wordsW (T, "LENGTH", 15) - S (4), y1, P::wordsW (T, "LENGTH", 15) + S (4), H };
        float y2 = two ? y1 : y1 + H + gap; float x2 = m; row ({ &copy, &paste, &clear, &more, &drag }, x2, y2); if (x2 + P::keyW (T, groove.getButtonText(), 14.0f) > rx) { x2 = m; y2 += H + gap; } row ({ &groove }, x2, y2); pPat = { 0, y, w, y2 + H + S (30) - y }; patHint = { m, y2 + H + S (2), w - 2 * m, S (26) }; y = pPat.getBottom() + m;
        // STEPS
        y0 = y + m; x = m + P::wordsW (T, "STEPS", 17) + S (14); const int nb = o.kit() != nullptr ? o.kit()->pattern[(size_t) o.pat].bars : 2; for (int k = 0; k < kDrumMaxBars; ++k) { bar[k].setVisible (k < nb); if (k < nb) row ({ &bar[k] }, x, y0); } row ({ &follow }, x, y0); const float sl = rightRow ({ &show }, rx, y0);
        // (the picked bar's own keys: after FOLLOW, or on a line of their own where eight bars leave no room)
        { x += S (10); float bw = 0; for (auto* b : { &copyBar, &pasteBar, &clearBar }) bw += (float) P::keyW (T, b->getButtonText(), 14.0f) + gap; float at = x; if (x + bw > sl) { y0 += H + gap; at = m; } row ({ &copyBar, &pasteBar, &clearBar }, at, y0); stepHint = { at, y0, (y0 > y + m + 1 ? rx : sl) - at, H }; }
        rowH = S (34); nameW = std::min (S (262), w * 0.24f); grid = { m, y0 + H + S (6), w - 2 * m, (float) shownLanes() * (rowH + rowGap()) }; pSteps = { 0, y, w, grid.getBottom() + S (10) - y }; y = pSteps.getBottom() + m;
        // LANE and STEP side by side
        const bool side = w > S (900); const float lw2 = side ? std::floor ((w - m) * 0.6f) : w; y0 = y + m; laneAt0 = { m, y0, lw2 - 2 * m, H };
        laneAt0.setRight (std::max (m + S (60), rightRow ({ &role, &from, &browse, &hear }, lw2 - m, y0)));
        const int per = std::max (4, std::min (7, (int) ((lw2 - 2 * m) / S (92)))); const float dw = (lw2 - 2 * m) / (float) per, dh = S (104); float dy = y0 + H + S (8);
        float ox = m; row ({ &tab[0], &tab[1], &tab[2] }, ox, dy); if (modulation.isVisible()) row ({ &modulation }, ox, dy); ox += S (12); for (auto* b : { &loopOn, &ping, &eqOn }) if (b->isVisible()) row ({ b }, ox, dy);
        if (o.tab == 2) { const float each = (lw2 - m - ox - 3 * gap) / 4; for (int k = 0; k < kInstInserts; ++k) slot[k].setBounds (juce::Rectangle<float> (ox + (float) k * (each + gap), dy, each, H).toNearestInt()); }
        dy += H + S (8); noFx = { m, dy, lw2 - 2 * m, S (40) }; { const float kw = P::keyW (T, plugWindow.getButtonText()); plugList.extraKeyW = kw / T.scale + 5.0f; plugList.setBounds (juce::Rectangle<float> (m, dy, lw2 - 2 * m, (float) ((kDials + per - 1) / per) * dh).toNearestInt()); plugWindow.setBounds (juce::Rectangle<float> (m + lw2 - 2 * m - kw - S (9), dy + S (8), kw, S (29)).toNearestInt()); }
        for (int k = 0; k < kDials; ++k) { dial[k]->dialLimit = S (62); dial[k]->setBounds (juce::Rectangle<float> (m + (float) (k % per) * dw, dy + (float) (k / per) * dh, dw, dh).toNearestInt()); }
        dy += (float) ((kDials + per - 1) / per) * dh + S (4); wave = { m, dy, lw2 - 2 * m, S (56) }; dy = wave.getBottom() + S (8); 
        pLane = { 0, y, lw2, dy + m - S (8) - y }; const float sx = side ? lw2 + m : 0, sy = side ? y : pLane.getBottom() + m, sw = side ? w - sx : w; const auto* pk = picked(); const bool fades = pk != nullptr && pk->shaped(); std::vector<int> dials = fades ? std::vector<int> { 4, 5, 1, 2, 3 } : std::vector<int> { 0, 1, 2, 3 }; const float sd = (sw - 2 * m) / (float) dials.size();
        for (int k = 0; k < (int) dials.size(); ++k) { auto& d = step[dials[(size_t) k]]; d->dialLimit = S (62); d->setBounds (juce::Rectangle<float> (sx + m + (float) k * sd, sy + m + H + S (8), sd, dh).toNearestInt()); }
        float cx = sx + m; const float cy = sy + m + H + S (8) + dh + S (8); row ({ &command }, cx, cy); float under = cy + H + S (6); rollView = {};
        if (over.isVisible()) { float need = cx; for (auto* b : { &over, &shape }) need += P::keyW (T, b->getButtonText(), 14.0f) + gap; float ky = cy; if (need > sx + sw - m) { cx = sx + m; ky += H + gap; } row ({ &over, &shape }, cx, ky); rollView = { sx + m, ky + H + S (8), sw - 2 * m, S (52) }; under = rollView.getBottom() + S (6); }
        cmdHint = { sx + m, under, sw - 2 * m, S (rollView.isEmpty() ? 60 : 40) }; pStep = { sx, sy, sw, side ? std::max (pLane.getHeight(), cmdHint.getBottom() + m - sy) : cmdHint.getBottom() + m - sy }; if (side) pLane.setHeight (pStep.getHeight()); stepAt = { sx + m, sy + m, sw - 2 * m, H }; y = std::max (pLane.getBottom(), pStep.getBottom()) + m;
        // EXPORT
        y0 = y + m; x = m + P::wordsW (T, "EXPORT", 17) + S (14); row ({ &toTracker, &asAudio }, x, y0); x += S (10); for (auto* b : { &how, &addTracks, &longer, &what, &tails, &agree }) if (b->isVisible()) row ({ b }, x, y0); rightRow ({ &go }, rx, y0);
        const int lines = o.exportAudio ? 0 : juce::jlimit (1, 24, plan.lines); saidAt = { m, y0 + H + S (6), w - 2 * m, S (24) * (float) std::max (1, (int) said.size()) }; table = { m, saidAt.getBottom() + S (6), w - 2 * m, plan.cells.empty() || o.exportAudio ? 0.0f : S (22) * (float) (lines + 1) + S (12) };
        pExp = { 0, y, w, (table.getHeight() > 0 ? table.getBottom() : saidAt.getBottom()) + m - y }; return (int) std::ceil (pExp.getBottom() + S (6));
    }
    juce::Rectangle<float> lengthAt, patHint, stepHint, laneAt0, wave, noFx, cmdHint, rollView, stepAt, saidAt; juce::StringArray said;

    void paint (juce::Graphics& g) override
    {
        const auto& T = modern::live(); auto S = [&T] (float v) { return T.s (v); }; const auto muted = P::col::of (0xa7b6c5), text = P::col::of (0xe8edf1), head = P::col::of (0x7fe2ff); const auto* q = o.kit();
        auto words = [&] (juce::Rectangle<float> r, const juce::String& t, float px, juce::Colour c, juce::Justification j = juce::Justification::centredLeft) { g.setColour (c); g.setFont (T.label (P::css (px))); g.drawFittedText (t, r.toNearestInt(), j, 2, 0.85f); };
        for (const auto& r : { pPat, pSteps, pLane, pStep, pExp }) P::panel (g, r, T);
        if (q == nullptr) return; const float H = S (36), m = S (12);
        words ({ m, pPat.getY() + m, S (200), H }, "PATTERNS", 17, head); words (lengthAt, "LENGTH", 15, text); words (patHint, o.straightNow ? "Tried drums and PLAY are heard at once now, without this track's effects and sends. The song, bounces and exports have them." : "Notes C-3 to G-3 start patterns 1 to 8, in the tracker or from the keys. Keys 1-8 pick one here. Space plays and stops.", 14, muted);
        words ({ m, pSteps.getY() + m, S (200), H }, "STEPS", 17, head); if (stepHint.getWidth() > S (240)) words (stepHint.reduced (S (8), 0), "Click: on / off. Drag up or down: velocity. Right-click: select", 14, muted, juce::Justification::centredRight);
        // the lanes
        const auto& p = q->pattern[(size_t) o.pat]; const int now = o.wasCur == o.pat ? o.wasStep : -1;   // (the step that is heard)
        for (int l = 0; l < shownLanes(); ++l)
        {
            const auto c = laneColour (l); auto n = nameBox (l); if (l == o.lane) { g.setColour (P::col::of (0x163b4d)); g.fillRoundedRectangle (n, S (3)); } if (l == o.dropLane) { g.setColour (P::col::focus); g.drawRoundedRectangle (n.reduced (S (1)), S (3), S (2)); }
            g.setColour (c); g.fillRoundedRectangle (n.withWidth (S (5)), S (2)); const auto& ins = q->song.instruments[(size_t) l]; const juce::String nm = q->laneUsed (l) ? juce::String (ins.name.empty() ? "SAMPLE" : ins.name).toUpperCase() : juce::String ("LANE " + juce::String (l + 1));
            words (n.withTrimmedLeft (S (12)).withRight (keyBox (l, 0).getX() - S (4)), nm, 16.5f, q->laneUsed (l) ? text : muted);
            for (int k = 0; k < 2; ++k) { const bool on = ((k == 0 ? q->mute : q->solo) >> l) & 1; auto b = keyBox (l, k); g.setColour (on ? P::col::of (k == 0 ? 0x6d4b1c : 0x1d5a44) : P::col::of (0x2a3742)); g.fillRoundedRectangle (b, S (3)); g.setColour (on ? P::col::of (k == 0 ? 0xe3ba56 : 0x79d9ad) : P::col::of (0x465866)); g.drawRoundedRectangle (b.reduced (S (0.5f)), S (3), S (1)); words (b, k == 0 ? "M" : "S", 14, text, juce::Justification::centred); }
            for (int i = 0; i < 16; ++i)
            {
                const int s = o.page * 16 + i; auto r = cell (l, i); g.setColour ((i >> 2) & 1 ? P::col::of (0x1c2733) : P::col::of (0x121922)); g.fillRoundedRectangle (r, S (3)); const bool here = s < p.lines(); const auto t = here ? p.at (l, s) : DrumStep {};
                // (PW.13) a roll: each of its hits where it falls, as tall as it is loud - over the steps it runs through too
                if (StepTiming h; here && ! (t.on() && t.hits == 1)) if (const int from = DrumKit::hitsInLine (p, l, s, h); from >= 0)
                {
                    const auto& st = p.at (l, from); const auto f = r.reduced (S (1)); const float gapOf = h.gap > 0 ? h.gap : (1.0f - (float) h.late / 6.0f) / (float) h.hits, first = h.gap > 0 ? h.first : (float) h.late / 6.0f, bw = std::max (S (1.5f), f.getWidth() * std::min (gapOf, 0.34f) * 0.72f);
                    g.setColour (c.withAlpha ((q->heard (l) ? 0.92f : 0.35f) * (from == s ? 1.0f : 0.72f)));
                    for (int k = 0; k < h.hits; ++k) { const float v = h.level[0] > 0 ? (float) h.level[(size_t) k] / 64.0f : (float) st.vel / 127.0f, bh = std::max (f.getHeight() * 0.12f, f.getHeight() * v); const float bx = f.getX() + f.getWidth() * (first + (float) k * gapOf); g.fillRect (bx, f.getBottom() - bh, std::min (bw, f.getRight() - bx), bh); }
                }
                if (t.on()) { auto f = r.reduced (S (1)); f = f.removeFromBottom (std::max (f.getHeight() * 0.12f, f.getHeight() * (float) t.vel / 127.0f)); g.setColour (q->heard (l) ? c.withAlpha (0.92f) : c.withAlpha (0.35f)); if (t.hits == 1) g.fillRect (f);
                              juce::String u; if (t.hits > 1) { u << "R" << (int) t.hits; if (t.over > 1) u << "/" << (int) t.over; if (t.shaped() && t.from != t.to) u << (t.from < t.to ? "+" : "-"); } if (t.pitch != 0) u << " " << (t.pitch > 0 ? "+" : "") << (int) t.pitch; if (t.late > 0 && (t.over == 1 || t.hits == 1)) u << " D" << (int) t.late; if (t.cmd != 0 || t.param != 0) u << " " << cmdText (t.cmd, t.param);
                              if (u.isNotEmpty()) { const auto a = r.reduced (S (3), S (1)).removeFromTop (S (15)); words (a.translated (S (1), S (1)), u.trim(), 11.5f, P::col::of (0x101821), juce::Justification::centredRight); words (a, u.trim(), 11.5f, P::col::of (0xffffff), juce::Justification::centredRight); } }
                const bool sel = l == o.selLane && s == o.selStep; g.setColour (sel || s == now ? P::col::of (0xffffff) : P::col::of (0x36414d)); g.drawRoundedRectangle (r.reduced (S (0.5f)), S (3), sel ? S (2) : S (1));
            }
        }
        // the lane
        const auto* x = in(); words (laneAt0, "LANE " + juce::String (o.lane + 1) + (q->laneUsed (o.lane) ? ": " + juce::String (x->name).toUpperCase() : juce::String (": NO SAMPLE")), 17, head);
        P::field (g, wave, T);
        if (x->hasData())
        {
            const auto w = wave.reduced (S (3)); const int n = (int) w.getWidth(); const auto len = x->data.size(); juce::Path pa; g.setColour (laneColour (o.lane)); for (int k = 0; k < n; ++k) { const size_t a = len * (size_t) k / (size_t) n, b = std::max (a + 1, len * (size_t) (k + 1) / (size_t) n); int lo = 0, hi = 0; const size_t st = std::max<size_t> (1, (b - a) / 24); for (size_t j = a; j < std::min (b, len); j += st) { lo = std::min (lo, (int) x->data[j]); hi = std::max (hi, (int) x->data[j]); } const float mid = w.getCentreY(), hh = w.getHeight() / 2; g.fillRect (w.getX() + (float) k, mid - hh * (float) hi / 32768.0f, 1.0f, std::max (1.0f, hh * (float) (hi - lo) / 32768.0f)); }
            g.setColour (P::col::of (0x121922).withAlpha (0.72f)); const float a = w.getX() + w.getWidth() * (float) x->rangeStart() / (float) len, b = w.getX() + w.getWidth() * (float) x->rangeEnd() / (float) len; g.fillRect (juce::Rectangle<float>::leftTopRightBottom (w.getX(), w.getY(), a, w.getBottom())); g.fillRect (juce::Rectangle<float>::leftTopRightBottom (b, w.getY(), w.getRight(), w.getBottom()));
        }
        else words (wave, "DROP A SAMPLE HERE, OR DOUBLE-CLICK TO BROWSE", 15, muted, juce::Justification::centred);
        if (o.tab == 2 && fx()->type == FxType::Plugin && ! plugList.isVisible()) words (noFx, juce::String (fx()->pluginName) + ": not loaded. " + proc.pluginHost.lastError (fx()->pluginKey), 15, text);
        if (o.tab == 2 && fx()->type == FxType::None) words (noFx, "Press a slot to put an effect on this lane.", 15, muted);
        // the step
        const bool has = o.selLane >= 0 && o.selStep < p.lines() && p.at (o.selLane, o.selStep).on(); words (stepAt, has ? "STEP " + juce::String (o.selStep + 1) + " - LANE " + juce::String (o.selLane + 1) : juce::String ("STEP"), 17, head);
        if (const auto* t = picked(); t != nullptr && t->hits > 1 && ! rollView.isEmpty())
        {
            P::field (g, rollView, T); const auto w = rollView.reduced (S (6), S (5)); const int n = t->hits, over_ = std::max<int> (1, t->over); const auto c = laneColour (o.selLane);
            g.setColour (P::col::of (0x36414d)); for (int k = 1; k < over_; ++k) g.fillRect (w.getX() + w.getWidth() * (float) k / (float) over_, w.getY(), S (1), w.getHeight());
            const float each = w.getWidth() / (float) n, bw = std::max (S (3), each * 0.55f); for (int k = 0; k < n; ++k) { const float bh = std::max (S (2), w.getHeight() * (float) t->hitVel (k) / 127.0f); g.setColour (c); g.fillRect (w.getX() + (float) k * each, w.getBottom() - bh, bw, bh); }
        }
        if (! has) words (cmdHint.withY (stepAt.getBottom() + S (8)), "Pick a step that is on: its velocity, pitch, roll, delay and one tracker command.", 15, muted, juce::Justification::topLeft);
        else { const auto& t = p.at (o.selLane, o.selStep); words (cmdHint, t.cmd != 0 || t.param != 0 ? juce::String (describeCommand (t.cmd, t.param)) : juce::String ("The tracker's own commands, with their own meaning, for this drum alone."), 14, muted, juce::Justification::topLeft); }
        // the export: what would be written, and where
        words ({ m, pExp.getY() + m, S (200), H }, "EXPORT", 17, head);
        for (int k = 0; k < said.size(); ++k) { auto r = saidAt.withHeight (S (24)).translated (0, S (24) * (float) k); const bool no = ! o.exportAudio && k > (plan.roles.empty() ? 0 : 1) && ! plan.ok; if (no) { g.setColour (P::col::of (0xe3ba56)); g.fillRect (r.withWidth (S (4)).reduced (0, S (3))); } words (r.withTrimmedLeft (no ? S (10) : 0), said[k], 15, no ? P::col::of (0xe3ba56) : text); }
        if (table.getHeight() > 0)
        {
            P::field (g, table, T); g.saveState(); g.reduceClipRegion (table.reduced (S (2)).toNearestInt()); const float rh = S (22), cw = std::max (S (150), (table.getWidth() - S (50)) / (float) std::max<size_t> (1, plan.lanes.size())); auto f = juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), S (15), juce::Font::plain)); g.setFont (f);
            auto mono = [&] (float cx, float cy, const juce::String& t, juce::Colour c) { g.setColour (c); g.drawText (t, juce::Rectangle<float> (cx, cy, cw - S (6), rh), juce::Justification::centredLeft, true); }; float ty = table.getY() + S (5);
            const auto cy = P::col::of (0x39c5f0); mono (table.getX() + S (8), ty, "LN", cy); for (size_t k = 0; k < plan.lanes.size(); ++k) mono (table.getX() + S (46) + (float) k * cw, ty, (k < plan.tracks.size() ? "TR " + juce::String (plan.tracks[k] + 1) + " " : juce::String()) + (k < plan.instruments.size() ? hex2 (plan.instruments[k] + 1) + " " : juce::String()) + juce::String (plan.names[k]).toUpperCase(), cy);
            for (int l = 0; l < juce::jlimit (1, 24, plan.lines); ++l) { ty += rh; mono (table.getX() + S (8), ty, hex2 (l), cy); for (size_t k = 0; k < plan.lanes.size(); ++k) { const auto* c = plan.cellAt ((int) k, l); static const char* const nn[] = { "C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-" }; auto two = [] (const juce::String& s) { return s.isEmpty() ? juce::String ("---") : s; };
                mono (table.getX() + S (46) + (float) k * cw, ty, c == nullptr ? juce::String ("--- -- --- ---") : juce::String (nn[(c->note - 1) % 12]) + juce::String ((c->note - 1) / 12) + " " + hex2 (c->instr) + " " + two (cmdText (c->cmd, c->param)) + " " + two (cmdText (c->cmd2, c->param2)), c == nullptr ? P::col::of (0x465c6f) : P::col::of (0xc3e8f5)); } }
            g.restoreState();
        }
    }
    void refresh()
    {
        auto* q = o.kit(); if (q == nullptr) return; const auto& p = q->pattern[(size_t) o.pat]; o.page = juce::jlimit (0, p.bars - 1, o.page); const auto* sy = o.synth(); const int cur = sy != nullptr ? sy->uiPattern.load() : -1, wait = sy != nullptr ? sy->uiQueued.load() : -1;
        for (int k = 0; k < kDrumPatterns; ++k) { bank[k].setToggleState (k == o.pat, juce::dontSendNotification); bank[k].onAccent = k == wait ? P::col::of (0xe3ba56) : k == cur ? P::col::of (0x79d9ad) : juce::Colours::transparentBlack; bank[k].setAlpha (k == o.pat || k == cur || k == wait || ! q->pattern[(size_t) k].empty() ? 1.0f : 0.6f); }
        static const char* const cn[] = { "CHANGE AT ONCE", "CHANGE AT THE NEXT BAR", "CHANGE AT THE PATTERN'S END" }; change.setButtonText (cn[(int) q->change]); for (int k = 0; k < 4; ++k) bars[k].setToggleState (p.bars == 1 << k, juce::dontSendNotification);
        for (int k = 0; k < kDrumMaxBars; ++k) bar[k].setToggleState (k == o.page, juce::dontSendNotification); follow.setToggleState (o.follow, juce::dontSendNotification); show.setButtonText (o.all16 ? "SHOW 8 LANES" : "SHOW 16 LANES"); paste.setEnabled (o.haveClip); groove.setToggleState (proc.song.drumLabGroove, juce::dontSendNotification); groove.setTooltip (proc.song.drumLabGroove ? "ON: EVERY STEP GOES WITH THE SONG'S GROOVE, AS THE TRACKER'S NOTES DO. A STEP WITH ITS OWN DELAY KEEPS IT" : "OFF: THE STEPS ARE STRAIGHT. ON, THEY GO WITH THE SONG'S GROOVE, AS THE TRACKER'S NOTES DO"); clear.setEnabled (! p.empty()); pasteBar.setEnabled (! o.barClip.empty()); clearBar.setEnabled (p.hitsInBar (o.page) > 0); { const auto n = "BAR " + juce::String (o.page + 1); copyBar.setTooltip ("COPY " + n + ", ALL 16 LANES"); pasteBar.setTooltip ("PASTE THE COPIED BAR OVER " + n + ", ALL 16 LANES"); clearBar.setTooltip ("CLEAR THE STEPS OF " + n + ", ALL 16 LANES"); }
        const bool used = q->laneUsed (o.lane); hear.setEnabled (used); role.setButtonText (roleName (q->roleOf (o.lane)) + (q->role[(size_t) o.lane] == DrumRole::FromName ? "?" : "")); role.setTooltip ("WHAT THIS LANE IS, FOR THE KICK + SNARE EXPORT. A ? MEANS IT WAS TAKEN FROM THE SAMPLE'S NAME"); const auto* x = in(); for (int k = 0; k < 3; ++k) tab[k].setToggleState (k == o.tab, juce::dontSendNotification);
        modulation.setToggleState (o.modulationOpen, juce::dontSendNotification);
        { const int i = proc.editorState.instrument; const bool in = o.tab == 2 && fx()->type == FxType::Plugin && proc.lanePluginAt (i, o.lane, o.fxSlot) != nullptr; plugWindow.setVisible (in); if (in) plugList.setLane (i, o.lane, o.fxSlot); plugList.setVisible (in); }   // (its five dials, as on every plug-in's page)
        for (auto* b : { &loopOn, &ping, &eqOn }) { b->setVisible (o.tab == 1); b->setEnabled (used); }
        loopOn.setToggleState (x->isLooped(), juce::dontSendNotification); ping.setToggleState (x->pingPong, juce::dontSendNotification); eqOn.setToggleState (x->eq.heard(), juce::dontSendNotification);
        for (int k = 0; k < kInstInserts; ++k) { const auto& f = q->song.mixer.inst[o.lane][k]; slot[k].setVisible (o.tab == 2); slot[k].setEnabled (used); slot[k].setButtonText (juce::String (k + 1) + " " + (f.type == FxType::None ? juce::String ("EMPTY") : f.type == FxType::Plugin ? juce::String (f.pluginName) : juce::String (fxShortName (f.type)))); slot[k].setToggleState (k == o.fxSlot && f.type != FxType::None, juce::dontSendNotification); slot[k].setAlpha (f.bypass ? 0.5f : 1.0f); }
        for (int k = 0; k < kDials; ++k)
        {
            const auto n = dialName (k); auto& s = *dial[k]; s.setVisible (n.isNotEmpty()); if (n.isEmpty()) continue; const int w = eqWhat (k);
            s.setLabel (n); s.bipolar = o.tab == 0 ? k == dpPitch || k == dpFine || k == dpPan || k == dpFilterEnv : o.tab == 1 && k >= 2 && w == 1;
            { static const Instrument blank = [] { Instrument b; b.amigaPan = false; b.pan = 128; b.volume = 64; return b; }(); s.defaultValue = o.tab == 2 ? fxParams (fx()->type)[(size_t) k].def : o.tab == 1 && k < 2 ? (float) k : drumParam01 (blank, knob (k)); }
            s.setValue (dialValue (k)); s.setAlpha (used ? 1.0f : 0.45f); s.setEnabled (used);
        }
        dressDials();
        const bool has = o.selLane >= 0 && o.selStep < p.lines() && p.at (o.selLane, o.selStep).on(); command.setVisible (has); const bool rolls = has && p.at (o.selLane, o.selStep).hits > 1; over.setVisible (rolls); shape.setVisible (rolls); { const bool f = has && p.at (o.selLane, o.selStep).shaped(); for (int k = 0; k < kStepDials; ++k) step[k]->setVisible (has && (k == 0 ? ! f : k > 3 ? f : true)); }
        if (has) { const auto& t = p.at (o.selLane, o.selStep); over.setButtonText (t.over > 1 ? "ROLL OVER " + juce::String ((int) t.over) + " STEPS" : juce::String ("ROLL INSIDE ITS STEP")); step[3]->setEnabled (! (rolls && t.over > 1)); step[0]->setValue ((float) (t.vel - 1) / 126); step[1]->setValue ((float) (t.pitch + 24) / 48); shape.setButtonText (shapeName (t)); step[4]->setValue ((float) (std::max<int> (1, t.from) - 1) / 126); step[5]->setValue ((float) (std::max<int> (1, t.to) - 1) / 126); step[2]->setValue ((float) (t.hits - 1) / (float) (kDrumMaxHits - 1)); step[3]->setValue ((float) t.late / 5); command.setButtonText (t.cmd != 0 || t.param != 0 ? "COMMAND " + cmdText (t.cmd, t.param) : juce::String ("NO COMMAND")); }
        // the export's plan, always as the song is now
        plan = planDrumExport (proc.song, asked()); said.clear(); toTracker.setToggleState (! o.exportAudio, juce::dontSendNotification); asAudio.setToggleState (o.exportAudio, juce::dontSendNotification); const auto a = asked();
        for (auto* b : { &how, &addTracks, &longer, &agree }) b->setVisible (! o.exportAudio); what.setVisible (o.exportAudio); tails.setVisible (o.exportAudio); what.setButtonText (audioName (o.audioWhat)); tails.setToggleState (o.tails, juce::dontSendNotification); tails.setVisible (o.exportAudio);
        if (o.exportAudio) { said.add ("PATTERN " + juce::String (o.pat + 1) + ", " + juce::String (p.bars) + (p.bars == 1 ? " BAR. " : " BARS. ") + (o.audioWhat == 0 ? "Made by BOUNCE into the first free instrument: chop, repitch, reverse or loop it like any break." : o.audioWhat == 3 && q->solo == 0 ? "No lane is in SOLO." : "The lanes as they sound here, before the mixer. MONITOR never changes a file.")); go.setButtonText (o.rendering() ? "CANCEL" : o.audioWhat == 0 ? "BOUNCE" : "EXPORT"); go.setEnabled (o.rendering() || (! p.empty() && (o.audioWhat != 3 || q->solo != 0))); return; }
        const bool one = a.how == DrumExport::SingleTrack; const bool ks = a.how == DrumExport::KickSnare; how.setButtonText (howName (a.how, a.track)); addTracks.setVisible (! one && (plan.needsTracks || plan.newTracks > 0)); addTracks.setToggleState (a.addTracks, juce::dontSendNotification); longer.setVisible (plan.needsLines || plan.newLines > 0); longer.setToggleState (a.lengthenBlock, juce::dontSendNotification); agree.setVisible (! one && plan.close > 0); agree.setToggleState (a.allowClose, juce::dontSendNotification); go.setButtonText ("EXPORT"); go.setEnabled (plan.ok);
        const int n = (int) plan.lanes.size(); said.add (n == 0 ? "PATTERN " + juce::String (o.pat + 1) + ": NOTHING TO EXPORT YET" : "PATTERN " + juce::String (o.pat + 1) + " INTO BLOCK " + juce::String (a.block) + ": " + juce::String (n) + (n == 1 ? " LANE = " : " LANES = ") + (one ? juce::String ("ONE TRACK") : ks ? juce::String (plan.tracksUsed) + (plan.tracksUsed == 1 ? " TRACK" : " TRACKS") : juce::String (n) + (n == 1 ? " TRACK" : " TRACKS")) + " AND " + juce::String (n) + (n == 1 ? " INSTRUMENT, " : " INSTRUMENTS, ") + juce::String (plan.lines) + " LINES (" + (plan.reused > 0 ? juce::String (plan.reused) + " THE SONG HAS ALREADY; " : juce::String()) + (one || ks ? juce::String() : juce::String (plan.freeTracks) + " TRACKS AND ") + juce::String (plan.freeInstruments) + " INSTRUMENTS FREE)" + (plan.newTracks > 0 ? ", THE SONG GOING TO " + juce::String (plan.newTracks) + " TRACKS" : juce::String()) + (plan.newLines > 0 ? ", THE BLOCK TO " + juce::String (plan.newLines) + " LINES" : juce::String()));
        if (ks && ! plan.roles.empty())
        {
            juce::StringArray by[3]; bool guess = false; for (size_t k = 0; k < plan.roles.size(); ++k) { by[(size_t) plan.roles[k] - 1].add (juce::String (plan.names[k]).toUpperCase() + (plan.guessed[k] ? "?" : "")); guess = guess || plan.guessed[k]; }
            juce::StringArray l; for (int k = 0; k < 3; ++k) if (! by[k].isEmpty()) l.add (roleName ((DrumRole) (k + 1)) + ": " + by[k].joinIntoString (", ")); said.add (l.joinIntoString ("    ") + (guess ? "    (?: TAKEN FROM ITS NAME - SAY IT WITH THE LANE'S ROLE KEY)" : ""));
        }
        for (const auto& w : plan.why) said.add (juce::String (w)); if (! one && plan.close > 0) for (const auto& w : plan.notes) said.add ("ABOUT THOSE: " + juce::String (w)); if (plan.notFaithful) said.add ("NOTHING IS LEFT OUT QUIETLY: PLAY IT LIVE ON ONE TRACK, GIVE EACH LANE A TRACK, OR EXPORT IT AS AUDIO."); if (! plan.muted.empty()) { juce::StringArray m; for (int l : plan.muted) m.add (juce::String (q->song.instruments[(size_t) l].name).toUpperCase()); said.add ("MUTED, SO LEFT OUT: " + m.joinIntoString (", ")); }
    }
};
}
