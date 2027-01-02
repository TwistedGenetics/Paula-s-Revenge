// Paula's Revenge - BREAK LAB's page (see BreakPage.h): what it does. How it is laid out and drawn is in BreakPagePaint.cpp
#include "BreakPage.h"
#include "ChoiceBox.h"
#include "Tooltips.h"
#include "modern/ModernTheme.h"
#include "modern/PolarPaint.h"
#include "../ChordPrefs.h"
#include "../engine/Bounce.h"
#include "../engine/StretchSync.h"
#include "RenderJob.h"

namespace prv::ui
{
namespace
{
    juce::String hex2 (int v) { return juce::String::toHexString (v).toUpperCase().paddedLeft ('0', 2); }
    juce::String two (int v) { return juce::String (v).paddedLeft ('0', 2); }
    juce::String count (int n, const char* one) { return juce::String (n) + " " + one + (n == 1 ? "" : "S"); }
    juce::String kindName (HitKind k) { return hitName (k); }
    bool played (const Cell& c) { return c.note > 0 && c.note <= kNoteMax; }
    // the dials of a slice: GAIN PITCH STRETCH / FILTER BITS ATTACK / DECAY GRAIN CYCLE CROSSFADE
    float turn (float v, float lo, float hi, float step) { return lo + step * std::round ((hi - lo) * juce::jlimit (0.0f, 1.0f, v) / step); }
    constexpr uint8_t kLate = cmdLetter ('M');
}
struct BreakPage::Hear : RenderJob
{
    Hear() : RenderJob ("BREAK LAB'S PREVIEW") {}
    uint64_t song = 0; int ins = -1; Hearing what = Hearing::None; int slice = -1, lines = 32, loop = 0; Instrument src; std::unique_ptr<Instrument> layer; BreakLabState state; Song settings; PaulaOptions opts; double rate = 48000;
    std::shared_ptr<const BreakLayers> live; std::vector<HitKind> kinds; bool mix = false; int track = 0, alone = -1; float peak = 0; std::unique_ptr<Player::Feed> feed;   // (PW.20; alone: one layer's own hit)
    PaulaProcessor::PreviewAudio audio; std::vector<int> points; juce::String problem; bool ok = false, tooLong = false;
    void render() override
    {
        // (PW.20: nothing here is turned down by itself any more: PEAK says how loud it is, BREAK, MIX TRIM and VOL are there to change it)
        src.layers = live; const float volume = (float) src.volume / 64.0f;
        if (what != Hearing::Pattern)
        {
            LabAudio r; if (alone >= 0) { r.left.assign (64, 0.0f); r.rate = rate; r.points = { 0 }; } else r = labRender (src, state, what == Hearing::Slice ? slice : -1, layer.get(), &stop); tooLong = r.tooLong; if (r.left.empty()) return;
            if (live != nullptr && live->any()) { auto k = alone >= 0 ? std::vector<HitKind> { layerSlotKind (alone) } : what == Hearing::Slice ? std::vector<HitKind> { slice < (int) kinds.size() ? kinds[(size_t) slice] : HitKind::Other } : kinds; addLayers (r, *live, k, true, &stop); } if (stop.load()) return; peak = r.peak * volume;
            if (mix)
            {
                // (the track's side or pan, and its level, as one of its notes has them)
                feed = std::make_unique<Player::Feed>(); auto& f = *feed; const bool two = ! r.right.empty(); if (! two) r.right = r.left; const int set = settings.trackPan[(size_t) track] >= 0 ? settings.trackPan[(size_t) track] : ! src.amigaPan ? src.pan : -1; const float p = set >= 0 ? std::clamp ((float) set / 127.5f - 1.0f, -1.0f, 1.0f) : two ? 0.0f : (settings.autoSide (track) == 0 ? -1.0f : 1.0f) * std::clamp (opts.stereoSep, 0.0f, 1.0f);
                const double by = r.rate / rate; const size_t n = std::max<size_t> (1, (size_t) ((double) r.left.size() / by)); f.l.resize (n); f.r.resize (n); for (size_t i = 0; i < n; ++i) { const double x = (double) i * by; const size_t a = std::min ((size_t) x, r.left.size() - 1), b = std::min (a + 1, r.left.size() - 1); const float q = (float) (x - (double) a), l = r.left[a] + (r.left[b] - r.left[a]) * q, g = r.right[a] + (r.right[b] - r.right[a]) * q; f.l[i] = l * (two ? 0.7f * std::min (1.0f, 1.0f - p) : 0.5f * (1.0f - p)); f.r[i] = g * (two ? 0.7f * std::min (1.0f, 1.0f + p) : 0.5f * (1.0f + p)); }
                f.instr = ins; f.track = track; f.lines = 0; loop = (int) n; points = r.points; for (auto& x : points) x = (int) ((double) x / by); ok = true; return;
            }
            for (auto* c : { &r.left, &r.right }) for (auto& v : *c) v *= volume;
            points = r.points; audio.left = std::move (r.left); audio.right = std::move (r.right); audio.rate = r.rate; ok = ! audio.left.empty(); return;
        }
        if (labSeconds (src, state) > labMostSeconds (src) * 1.001) { tooLong = true; return; }
        auto song = labPreviewSong (settings, src, state, layer.get(), &stop); if (song == nullptr || stop.load()) return; auto& in = song->instruments[0]; if (in.stretchMode > 0 && in.syncLines > 0) { stretch::begin (in); if (auto r = stretch::make (in, song->tempo, song->speed)) stretch::apply (in, std::move (*r)); else stretch::restore (in); }
        if (mix) { feed = std::make_unique<Player::Feed>(); makeFeed (std::move (song), settings, track, ins, opts, rate, *feed); lines = state.patternLines(); loop = lines * 1000; ok = true; return; }
        BounceRange range; range.line1 = state.patternLines() - 1; range.progress = progressFn(); BounceResult made; std::string error; if (! bounceRange (*song, opts, rate, range, made, [] (int, const Instrument&, double) { return std::unique_ptr<PluginSynth>(); }, error)) { problem = error; return; }
        // (round and round: what rings past the end is heard over the start)
        const size_t n = (size_t) std::max (64, juce::roundToInt (made.secondsPerLine * state.patternLines() * rate)); for (auto* c : { &made.left, &made.right }) { for (size_t i = n; i < c->size(); ++i) (*c)[i % n] += (*c)[i]; c->resize (n, 0.0f); }
        for (auto* c : { &made.left, &made.right }) for (float v : *c) peak = std::max (peak, std::abs (v));
        lines = state.patternLines(); loop = (int) n; audio.left = std::move (made.left); audio.right = std::move (made.right); audio.rate = rate; ok = true;
    }
};
// ---- (ChatGPT's second review of PW.19, 1 Jan 2027) what was asked for, as it was when it was asked: the project, the instrument and what this page kept for it, the block, track and place in the
// sequence. What finishes later is done there or not at all - never where the cursor happens to be by then. Everything is looked at before the first change, so nothing is half done
struct BreakPage::Ask
{
    uint64_t song = 0; int ins = 0, block = 0, track = 0, seqPos = 0, lines = 0, mode = 0, blocks = 0, length = 0, more = 0; bool place = false, phrase = false;   // place: it is written into the song; more: blocks it adds
    std::shared_ptr<const BreakLabState> lab; BreakLabState s; std::vector<HitKind> kinds; std::vector<Cell> column; std::vector<int> sequence; juce::String placed;
};
struct BreakPage::Build : RenderJob
{
    Build() : RenderJob ("BREAK LAB'S NEW INSTRUMENT") {}
    AskRef from; bool quiet = false; std::function<void (int)> then; Instrument src; std::unique_ptr<Instrument> layer; BreakLabState state; Instrument made; float lower = 0; bool bake = false;
    void render() override { made = labInstrument (src, state, layer.get(), lower, &stop, bake ? src.layers.get() : nullptr); }
};

BreakPage::BreakPage (PaulaProcessor& p) : proc (p)
{
    setWantsKeyboardFocus (true); setOpaque (true); auto& st = proc.editorState;
    auto add = [this] (PixButton& b, const juce::String& tip, std::function<void()> fn) { b.getProperties().set ("prvModern", true); b.getProperties().set ("prvKind", 0); b.setClickingTogglesState (false); b.setWantsKeyboardFocus (false); b.setMouseClickGrabsKeyboardFocus (false); b.onClick = std::move (fn); if (tip.isNotEmpty()) setTip (&b, tip); addAndMakeVisible (b); };
    auto list = [&add] (PixButton& b, const juce::String& tip, std::function<void()> fn) { add (b, tip, std::move (fn)); b.getProperties().set ("prvDropdown", true); };
    auto line = [this] (PixSlider& s, float start, std::function<juce::String (float)> text, std::function<void (float)> fn) { s.getProperties().set ("prvModern", true); s.rangeLook = s.rangeAccent = true; s.defaultValue = start; s.format = std::move (text); s.onChange = std::move (fn); addAndMakeVisible (s); };
    auto pct = [] (float v) { return juce::String (juce::roundToInt (v * 100)) + "%"; };
    add (closeBtn, "Back to where you were (ESC or CMD+6)", [this] { if (onClose) onClose(); });
    add (againBtn, "Forget everything BREAK LAB keeps for this instrument and start from its own slices. Its sample and the song stay as they are; UNDO brings it back", [this]
    {
        const int ins = instrument(); if (proc.song.instruments[(size_t) ins].lab == nullptr) { status ("NOTHING HAS BEEN CHANGED HERE YET"); return; }
        proc.history.instrument (ins, "BREAK LAB: START AGAIN"); std::shared_ptr<const BreakLabState> none; proc.withLock ([&] { std::swap (proc.song.instruments[(size_t) ins].lab, none); }); selectedMarker = step = bar = 0; changed(); status ("BREAK LAB STARTS AGAIN FROM THE INSTRUMENT'S OWN SLICES - UNDO BRINGS IT BACK");
    });
    // ---- SOURCE
    add (playBreakBtn, "Hear the whole break with its slices' settings and the layer, once", [this] { hearing == Hearing::Break ? stopSound() : playBreak(); });
    list (cutBtn, "Where the slices are cut: at the hits it finds, or in equal parts", [this]
    {
        const int v[] = { 0, 4, 8, 16, 32, 64 }; int now = 0; for (int k = 0; k < 6; ++k) if (v[k] == state().cut) now = k;
        choose ("CUT THE BREAK", { "AUTO: AT ITS HITS", "4 EQUAL", "8 EQUAL", "16 EQUAL", "32 EQUAL", "64 EQUAL" }, now, [this] (int k) { const int c[] = { 0, 4, 8, 16, 32, 64 }; edit ("BREAK LAB: CUT", false, [&] (BreakLabState& s) { s.cut = c[k]; }); sliceAuto(); });
    });
    add (detectBtn, "Cut it again with CUT and SENS. Locked slices stay exactly where they are, with their settings", [this] { sliceAuto(); });
    line (sens, 0.5f, [] (float v) { return juce::String (1 + juce::roundToInt (v * 99)); }, [this] (float v) { edit ("BREAK LAB: SENS", true, [v] (BreakLabState& s) { s.sens = 1 + juce::roundToInt (v * 99); }); });
    list (barsBtn, "How many bars the break lasts: this gives its tempo", [this] { choose ("THE BREAK LASTS", { "1 BAR", "2 BARS", "4 BARS" }, state().bars == 4 ? 2 : state().bars - 1, [this] (int k) { edit ("BREAK LAB: SOURCE BARS", false, [k] (BreakLabState& s) { s.bars = 1 << k; s.bpm = 0; }); }); });
    bpm.noSteppers = true; bpm.getProperties().set ("prvModern", true); bpm.onChange = [this] (int v) { edit ("BREAK LAB: BPM", true, [v] (BreakLabState& s) { s.bpm = v; }); }; setTip (&bpm, "The break's own tempo. From SOURCE BARS unless you set it: drag it, or double-click to type"); addAndMakeVisible (bpm);
    add (fitBtn, "On: the break lasts as many lines as it has beats, whatever the song's tempo (BEAT SYNC). Heard in PREVIEW; set on the instrument when its notes go into the song", [this] { edit ("BREAK LAB: FIT TO TEMPO", false, [] (BreakLabState& s) { s.fit = ! s.fit; }); });
    add (keepBtn, "With FIT TO TEMPO: stretched to the tempo so its pitch stays. Off: played faster or slower, as a sampler does", [this] { edit ("BREAK LAB: KEEP PITCH", false, [] (BreakLabState& s) { s.keepPitch = ! s.keepPitch; if (s.keepPitch) s.fit = true; }); });
    add (zoomOut, "", [this] { zoom = std::max (1, zoom / 2); centreView(); refresh(); }); add (zoomIn, "A closer look at the wave, round the picked slice (or the wheel over it with CMD)", [this] { zoom = std::min (32, zoom * 2); centreView(); refresh(); });
    add (addBtn, "A new slice in the middle of the picked one (or double-click the wave where you want it)", [this]
    {
        const auto& s = state(); const int n = (int) s.slices.size(); if (n == 0) return; const int a = s.slices[(size_t) selectedMarker].at, b = selectedMarker + 1 < n ? s.slices[(size_t) selectedMarker + 1].at : (int) source().data.size(); addMarker ((a + b) / 2);
    });
    add (deleteBtn, "Take the picked slice's marker away: its sound joins the slice before it (DELETE). The first one and locked ones stay", [this] { deleteMarker (selectedMarker); });
    // ---- PATTERN PREVIEW
    add (previewBtn, "Hear the pattern round and round at the song's tempo, without touching the song (SPACE)", [this] { playPattern(); }); add (stopBtn, "Stop what is heard here", [this] { stopSound(); dropBuild(); });
    list (patBarsBtn, "How long the preview is", [this] { choose ("THE PREVIEW LASTS", { "1 BAR", "2 BARS", "4 BARS" }, state().patternBars == 4 ? 2 : state().patternBars - 1, [this] (int k) { const int n = 1 << k; edit ("BREAK LAB: BARS", false, [n] (BreakLabState& s) { const int was = s.patternLines(); s.patternBars = n; for (int l = was; l < s.patternLines(); ++l) s.pattern[(size_t) l] = s.pattern[(size_t) (l % was)]; for (int l = s.patternLines(); l < kLabLines; ++l) s.pattern[(size_t) l] = {}; s.canRevert = false; }); bar = std::min (bar, n - 1); step = std::min (step, n * 16 - 1); refresh(); }); });
    list (styleBtn, "The kind of beat WRITE BEAT, MUTATE and RE-ROLL BAR write - or the break as it was recorded", [this]
    {
        juce::StringArray n { "AS RECORDED (PUTS THE BREAK'S OWN PATTERN BACK)" }; for (int k = 0; k < kBeatStyles; ++k) n.add (beatStyleName (k));
        choose ("STYLE", n, state().style + 1, [this] (int k)
        {
            if (k > 0) { edit ("BREAK LAB: STYLE", false, [k] (BreakLabState& s) { s.style = k - 1; }); status (juce::String ("STYLE: ") + beatStyleName (k - 1) + " - WRITE BEAT WRITES ONE"); return; }
            LabPlaced r; edit ("BREAK LAB: AS RECORDED", false, [&r] (BreakLabState& s, const Instrument& in) { r = labAsPlayed (in, s); s.canRevert = false; });
            status ("THE BREAK'S OWN PATTERN" + (r.crowded + r.beyond > 0 ? " - " + count (r.crowded + r.beyond, "HIT") + " COULD NOT BE PLACED: TOO CLOSE TOGETHER FOR 16 LINES A BAR" : juce::String()));
        });
    });
    add (writeBtn, "A new beat in this STYLE from the break's own kicks, snares and hats. Again for another", [this] { writeBeat(); });
    add (mutateBtn, "A few changes to the pattern: how many, WILD on the PATTERN tab says", [this] { mutate(); });
    add (rerollBtn, "Only the picked bar is written again", [this] { rerollBar(); });
    add (copyBtn, "Copy the picked bar", [this] { copyBar(); }); add (pasteBtn, "Put the copied bar over the picked one", [this] { pasteBar(); });
    list (timingBtn, "EXACT: each hit where the break has it, with a late or early command (Mxx). 1/16 GRID: on the lines", [this]
    {
        choose ("TIMING OF THE NOTES", { "EXACT: WHERE THE BREAK HAS THEM (MXX COMMANDS)", "1/16 GRID: ON THE LINES" }, state().exact ? 0 : 1, [this] (int k)
        { edit ("BREAK LAB: TIMING", false, [k] (BreakLabState& s) { s.exact = k == 0; if (k == 1) for (auto& c : s.pattern) { if (c.cmd == kLate) c.cmd = c.param = 0; if (c.cmd2 == kLate) c.cmd2 = c.param2 = 0; } }); });
    });
    list (trackBtn, "The track CHOP HERE, MAKE BLOCK and 4 VARIATIONS write on", [this, &st] { juce::StringArray n; for (int k = 0; k < proc.song.numTracks; ++k) { const juce::String nm (proc.song.trackNames[(size_t) k]); n.add ("TRACK " + juce::String (k + 1) + (nm.isNotEmpty() ? ": " + nm.toUpperCase() : juce::String())); } choose ("WHICH TRACK?", n, st.track, [this, &st] (int k) { st.track = k; changed(); }); });
    add (chopBtn, "The preview's notes onto this block's track, as ordinary notes you can edit. Asks first if something is there", [this] { chopHere(); });
    add (makeBtn, "A new block after this one with the preview on the track", [this] { makeBlock(); });
    add (phraseBtn, "The preview as a phrase of the instrument: one note plays it", [this] { toPhrase(); });
    add (variationsBtn, "Four new blocks: two changed a little, a new beat, and a new beat that ends in a ghost roll", [this] { variations(); });
    // ---- the tabs
    for (int k = 0; k < 4; ++k) add (tabs[k], "", [this, k] { setTab (k); });
    add (prevBtn, "The slice before (UP)", [this] { pickSlice (selectedMarker - 1); }); add (nextBtn, "The next slice (DOWN)", [this] { pickSlice (selectedMarker + 1); });
    list (kindBtn, "What this hit is. AUTO listens to it", [this]
    {
        const auto& s = state(); if (s.slices.empty()) return; const int i = selectedMarker, now = s.slices[(size_t) i].kind;
        choose ("SLICE " + two (i + 1) + " IS", { "A KICK", "A SNARE", "A HAT", "SOMETHING ELSE", "AUTO: AS IT IS HEARD" }, now < 0 ? 4 : now, [this, i] (int k) { edit ("BREAK LAB: SLICE " + juce::String (i + 1) + "'S KIND", false, [i, k] (BreakLabState& s) { if (i < (int) s.slices.size()) s.slices[(size_t) i].kind = k == 4 ? -1 : k; }); });
    });
    auto onSlice = [this] (const char* what, std::function<void (LabSlice&)> fn) { const int i = selectedMarker; edit (juce::String ("BREAK LAB: ") + what, false, [i, fn] (BreakLabState& s) { if (i < (int) s.slices.size()) fn (s.slices[(size_t) i]); }); };
    add (reverseBtn, "This slice plays backwards", [onSlice] { onSlice ("REVERSE", [] (LabSlice& h) { h.reverse = ! h.reverse; }); });
    add (lockBtn, "Locked: DETECT and CUT leave this slice where it is, and it can't be moved or deleted by accident", [onSlice] { onSlice ("LOCK", [] (LabSlice& h) { h.lock = ! h.lock; }); });
    add (hearBtn, "Hear this slice as it is set (click it in the wave)", [this] { playSlice (selectedMarker); });
    static const char* const dn[kDials] = { "GAIN", "PITCH", "STRETCH", "FILTER", "BITS", "ATTACK", "DECAY", "GRAIN CYCLE", "CROSSFADE" };
    static const char* const dt[kDials] = { "How loud this slice is", "Semitones. On its own it is a sampler's pitch: higher is shorter. With STRETCH or LENGTH its length stays", "How long it lasts, its pitch kept: the Akai kind of timestretch", "Left of the middle a low-pass, right of it a high-pass", "Fewer bits: rougher",
                                            "Eases its start in", "100%: it rings as recorded. Less: it dies away sooner", "The size of STRETCH's grains: small buzzes, large stutters", "How softly each slice hands over to the next in PLAY BREAK and SAVE NEW (the whole break's)" };
    for (int k = 0; k < kDials; ++k)
    {
        dial[k] = std::make_unique<PixSlider> (dn[k]); auto& s = *dial[k]; s.rotary = s.knob = s.nameBelow = true; s.bipolar = k == 1 || k == 3; s.getProperties().set ("prvModern", true);
        const float start[kDials] = { 24.0f / 36, 0.5f, std::log (4.0f) / std::log (80.0f), 0.5f, 1, 0, 1, 34.0f / 99, 0.05f }; s.defaultValue = start[k]; s.format = [this, k] (float v) { return dialText (k, v); }; s.onChange = [this, k] (float v) { setDial (k, v); }; setTip (&s, dt[k]); addAndMakeVisible (s);
    }
    list (lengthBtn, "How long this slice lasts: as recorded, or a note value at the break's tempo (stretched, its pitch kept)", [this, onSlice] 
    {
        const auto& s = state(); if (s.slices.empty()) return; const int i = selectedMarker; juce::StringArray n; int now = 0; const auto order = labLengthOrder();
        for (int k = 0; k < kLabLengths; ++k) { const int v = order[(size_t) k]; const auto why = lengthText (i, v); n.add (juce::String (labLength (v).name) + (why.isEmpty() ? juce::String() : "   (" + why + ")")); if (s.slices[(size_t) i].length == v) now = k; }
        choose ("SLICE " + two (i + 1) + " LASTS", n, now, [this, onSlice, order, i] (int k) { const int v = order[(size_t) k]; if (const auto why = lengthText (i, v); why.isNotEmpty()) { status (juce::String (labLength (v).name) + " " + why + " - SLICE " + two (i + 1) + " IS AS IT WAS"); return; } onSlice ("LENGTH", [v] (LabSlice& h) { h.length = v; }); });
    });
    add (keepTimeBtn, "On: every slice starts where it did, so the break stays in time whatever is done to them. Off: a longer slice pushes the rest along", [this] { edit ("BREAK LAB: KEEP TIME", false, [] (BreakLabState& s) { s.keepTime = ! s.keepTime; }); });
    add (toAllBtn, "This slice's settings on every slice", [this] { const int i = selectedMarker; edit ("BREAK LAB: TO ALL", false, [i] (BreakLabState& s) { if (i >= (int) s.slices.size()) return; const auto from = s.slices[(size_t) i]; for (auto& h : s.slices) h.takeProcessing (from); }); status ("EVERY SLICE IS SET LIKE SLICE " + two (i + 1) + " - UNDO GOES BACK"); });
    add (resetBtn, "This slice as it was recorded", [onSlice] { onSlice ("RESET SLICE", [] (LabSlice& h) { h.reset(); }); });
    add (resetAllBtn, "Every slice as it was recorded. Their places stay", [this] { edit ("BREAK LAB: RESET ALL", false, [] (BreakLabState& s) { for (auto& h : s.slices) h.reset(); s.crossfade = 1.0f; s.keepTime = true; }); });
    add (keepSlicesBtn, "The markers onto the instrument itself: C-3 plays slice 1, C#3 slice 2... Its sound stays as it is", [this] { keepSlices(); });
    for (auto* b : { &saveNewBtn, &layerSaveBtn }) add (*b, "The break as it is heard now, with its settings and its layer, as a new instrument. This one stays as it is", [this] { saveNew(); });
    // GROOVE
    add (takeBtn, "Listens to how this break is played: how late each 1/16 is, and how loud", [this]
    {
        bool got = false; edit ("BREAK LAB: GET GROOVE", false, [&got] (BreakLabState& s, const Instrument& in) { got = labTakeGroove (in, s); }); int most = 0; for (auto v : state().groove.late) most = std::max (most, (int) v);
        status (! got ? juce::String ("TOO FEW HITS TO HEAR A GROOVE IN (IT NEEDS FOUR)") : most == 0 ? juce::String ("THE GROOVE IS STRAIGHT: EVERY HIT IS ON ITS LINE") : "GROOVE TAKEN: UP TO " + juce::String (most) + "% OF A LINE LATE - APPLY PUTS IT ON THE PREVIEW");
    });
    add (grooveResetBtn, "Forget the groove", [this] { edit ("BREAK LAB: RESET GROOVE", false, [] (BreakLabState& s) { s.groove = {}; s.grooveTaken = false; }); });
    list (grooveFromBtn, "This break's own groove, one you saved, or a ready one", [this]
    {
        juce::StringArray n { "THIS BREAK'S OWN (GET GROOVE)" }; std::vector<LabGroove> g { {} }; for (const auto& [nm, v] : savedGrooves()) { n.add ("SAVED: " + nm); g.push_back (v); } for (int k = 0; k < kReadyGrooves; ++k) { n.add (readyGrooveName (k)); g.push_back (readyGroove (k)); }
        choose ("GROOVE", n, -1, [this, g, n] (int k) { if (k == 0) { takeBtn.onClick(); return; } edit ("BREAK LAB: GROOVE", false, [&] (BreakLabState& s) { s.groove = g[(size_t) k]; s.grooveTaken = true; }); status ("GROOVE: " + n[k]); });
    });
    line (grooveAmount, 0.65f, pct, [this] (float v) { edit ("BREAK LAB: GROOVE AMOUNT", true, [v] (BreakLabState& s) { s.grooveAmount = juce::roundToInt (v * 100); }); });
    list (targetBtn, "SELECTED TRACK: the preview, and so the track it goes to. ALL TRACKS: every track of the block you are on, in the song", [this] { choose ("THE GROOVE GOES ON", { "SELECTED TRACK (THE PREVIEW)", "ALL TRACKS OF THIS BLOCK, IN THE SONG" }, state().grooveAll ? 1 : 0, [this] (int k) { edit ("BREAK LAB: GROOVE TARGET", false, [k] (BreakLabState& s) { s.grooveAll = k == 1; }); }); });
    add (grooveTimeBtn, "The groove moves notes (Mxx commands)", [this] { edit ("BREAK LAB: GROOVE TIMING", false, [] (BreakLabState& s) { s.grooveTiming = ! s.grooveTiming; }); });
    add (grooveVolBtn, "The groove turns notes up and down (Cxx commands)", [this] { edit ("BREAK LAB: GROOVE VOLUME", false, [] (BreakLabState& s) { s.grooveVolume = ! s.grooveVolume; }); });
    add (grooveApplyBtn, "Says first if notes with timing of their own would be changed", [this] { applyGroove(); });
    add (grooveSaveBtn, "Keep this groove for any song: four places", [this] { saveGroove(); });
    // LAYER
    list (layerBtn, "A drum under this break's own: one sample, or another sliced break, kick under kick and snare under snare", [this]
    {
        juce::StringArray n { "OFF" }; std::vector<int> at { -1 }; const int me = instrument(); int now = 0;
        for (int i = 0; i < kMaxInstruments; ++i) if (const auto& x = proc.song.instruments[(size_t) i]; i != me && x.hasData() && ! x.isPlugin()) { if (state().layer == i) now = (int) at.size(); n.add (insName (i) + (x.numSlices() > 1 ? "  (" + juce::String (x.numSlices()) + " SLICES)" : juce::String())); at.push_back (i); }
        if (at.size() == 1) { status ("THE SONG HAS NO OTHER SAMPLE INSTRUMENT TO LAYER - LOAD ONE FIRST"); return; } choose ("THE LAYER", n, now, [this, at] (int k) { edit ("BREAK LAB: LAYER", false, [&] (BreakLabState& s) { s.layer = at[(size_t) k]; }); });
    });
    layerLevel.rotary = layerLevel.knob = layerLevel.nameBelow = true; layerLevel.getProperties().set ("prvModern", true); layerLevel.defaultValue = 16.0f / 36; layerLevel.format = [] (float v) { const float d = turn (v, -24, 12, 0.5f); return (d > 0 ? "+" : "") + juce::String (d, d == std::floor (d) ? 0 : 1) + " dB"; };
    layerLevel.onChange = [this] (float v) { edit ("BREAK LAB: LAYER LEVEL", true, [v] (BreakLabState& s) { s.layerLevel = turn (v, -24, 12, 0.5f); }); }; addAndMakeVisible (layerLevel);
    for (int k = 0; k < 4; ++k) add (layerKind[k], "", [this, k] { edit ("BREAK LAB: LAYER " + kindName ((HitKind) k) + "S", false, [k] (BreakLabState& s) { s.layerKinds[(size_t) k] = ! s.layerKinds[(size_t) k]; }); });
    add (hearLayerBtn, "Hear the picked slice with its layer", [this] { playSlice (selectedMarker); });
    // PATTERN
    static const char* const tt[kLabTools] = { "Blocks of the pattern change places, and some say again what was just played", "Quiet extra hits in the gaps", "Other slices where there were these", "Single hits become fast repeats", "The hits trade places", "The end becomes a roll, quiet to loud", "The first half over the whole length", "All of it in half the time, twice",
                                               "Everything moves along and comes round again", "A little off in time and level, as hands are", "Part of the way to another pattern", "All of it a little earlier or later" };
    for (int k = 0; k < kLabTools; ++k) { add (toolBtn[k], tt[k], [this, k] { edit ("BREAK LAB: TOOL", true, [k] (BreakLabState& s) { s.tool = k; }); resized(); }); toolBtn[k].setButtonText (labToolName (k)); }
    for (int k = 0; k < 2; ++k)
    {
        line (askAmount[k], 0.5f, [this, k] (float v) { const auto& a = labToolAsk (cur.tool); return juce::String (a.lo[k] + juce::roundToInt (v * (float) (a.hi[k] - a.lo[k]))) + (juce::String (a.unit[k]) == "%" ? "%" : ""); },
              [this, k] (float v) { edit ("BREAK LAB: TOOL AMOUNT", true, [v, k] (BreakLabState& s) { const auto& a = labToolAsk (s.tool); s.ask[(size_t) s.tool][(size_t) k] = a.lo[k] + juce::roundToInt (v * (float) (a.hi[k] - a.lo[k])); }); });
        list (askChoice[k], "", [this, k] { const int t = state().tool; const auto& a = labToolAsk (t); juce::StringArray n; for (auto* c : a.choice[k]) n.add (c); choose (juce::String (labToolName (t)) + ": " + a.name[2 + k], n, state().ask[(size_t) t][(size_t) (2 + k)], [this, k, t] (int v) { edit ("BREAK LAB: TOOL CHOICE", false, [=] (BreakLabState& s) { s.ask[(size_t) t][(size_t) (2 + k)] = v; }); }); });
    }
    line (wild, 0.5f, pct, [this] (float v) { edit ("BREAK LAB: WILD", true, [v] (BreakLabState& s) { s.wild = juce::roundToInt (v * 100); }); }); setTip (&wild, "How far WRITE BEAT, MUTATE and RE-ROLL BAR go");
    add (applyBtn, "The tool, on the preview. Again for another go; UNDO or REVERT to go back", [this] { applyTool(); });
    add (revertBtn, "The pattern as it was before the last tool", [this] { edit ("BREAK LAB: REVERT", false, [] (BreakLabState& s) { if (s.canRevert) { s.pattern = s.before; s.canRevert = false; } }); });
    setUpLayers(); seed = (juce::uint32) juce::Time::currentTimeMillis();
}
BreakPage::~BreakPage() { RenderJob::release (std::move (hear)); RenderJob::release (std::move (build)); }

// ---------------------------------------------------------------- what it rests on
int BreakPage::instrument() const { return juce::jlimit (0, kMaxInstruments - 1, proc.editorState.instrument); }
juce::String BreakPage::insName (int i) const { const auto& in = proc.song.instruments[(size_t) i]; return hex2 (i + 1) + " " + juce::String::fromUTF8 ("\xc2\xb7") + " " + (in.name.empty() ? juce::String (in.hasData() ? "(NO NAME)" : "(EMPTY)") : juce::String (in.name).toUpperCase()); }
const Instrument& BreakPage::source() { take(); return stretched ? unstretched : proc.song.instruments[(size_t) instrument()]; }
const BreakLabState& BreakPage::state() { take(); return cur; }
const std::vector<HitKind>& BreakPage::kinds() { take(); return curKinds; }
void BreakPage::take()
{
    const int ins = instrument(); const auto& in = proc.song.instruments[(size_t) ins];
    if (proc.songInstance != curSong) { dragMoved = false; dragMarker = -1; }
    if (dragMoved || (ins == curIns && proc.songInstance == curSong && in.lab.get() == curLab && in.data.size() == curLength && in.data.data() == curData && in.slices == curSlices)) return;
    const bool other = ins != curIns || proc.songInstance != curSong; curIns = ins; curSong = proc.songInstance; curLab = in.lab.get(); curLength = in.data.size(); curData = in.data.data(); curSlices = in.slices;
    stretched = ! in.stretchSrc.empty(); if (stretched) unstretched = stretch::original (in); else unstretched = Instrument {};
    const auto& src = stretched ? unstretched : in; cur = src.hasData() && ! in.isPlugin() ? labFor (src) : BreakLabState {}; placedText.clear();
    if (! cur.slices.empty() && ! cur.patternMade) { const auto r = labAsPlayed (src, cur); if (r.crowded + r.beyond > 0) placedText = count (r.crowded + r.beyond, "HIT") + " TOO CLOSE TO ANOTHER FOR A LINE OF " + (r.crowded + r.beyond == 1 ? "ITS" : "THEIR") + " OWN"; }
    curKinds = cur.slices.empty() ? std::vector<HitKind> {} : labKinds (src, cur); if (other) { selectedMarker = step = bar = 0; zoom = 1; viewFrom = 0; }
    selectedMarker = juce::jlimit (0, std::max (0, (int) cur.slices.size() - 1), selectedMarker); step = std::min (step, cur.patternLines() - 1); bar = std::min (bar, cur.patternBars - 1);
}
const Instrument* BreakPage::layerIn() { const int l = state().layer; if (l < 0 || l >= kMaxInstruments || l == instrument()) return nullptr; const auto& in = proc.song.instruments[(size_t) l]; return in.hasData() && ! in.isPlugin() ? &in : nullptr; }
void BreakPage::edit (const juce::String& what, bool merge, const std::function<void (BreakLabState&)>& fn) { edit (what, merge, [&fn] (BreakLabState& s, const Instrument&) { fn (s); }); }
void BreakPage::edit (const juce::String& what, bool merge, const std::function<void (BreakLabState&, const Instrument&)>& fn)
{
    const auto& src = source(); if (cur.slices.empty()) { status ("INSTRUMENT " + hex2 (instrument() + 1) + " HAS NO SAMPLE - LOAD A BREAK FIRST"); return; }
    // (a preview that is still the break as recorded goes on being it when its slices, tempo or timing change)
    auto next = cur, own = cur; labAsPlayed (src, own); const bool recorded = own.pattern == cur.pattern && own.patternBars == cur.patternBars; fn (next, src);
    if (recorded && next.pattern == cur.pattern && next.patternBars == cur.patternBars && (next.points() != cur.points() || next.bars != cur.bars || next.bpm != cur.bpm || next.exact != cur.exact)) { const auto r = labAsPlayed (src, next); placedText = r.crowded + r.beyond > 0 ? count (r.crowded + r.beyond, "HIT") + " TOO CLOSE TO ANOTHER FOR A LINE OF " + (r.crowded + r.beyond == 1 ? "ITS" : "THEIR") + " OWN" : juce::String(); }
    else if (! (next.pattern == cur.pattern)) placedText.clear();
    if (next == cur) { refresh(); return; }
    const int ins = instrument(); const bool slices = next.slices != cur.slices, heard = ! (next.slices == cur.slices && next.pattern == cur.pattern && next.patternBars == cur.patternBars && next.layer == cur.layer && next.layerLevel == cur.layerLevel && next.layerKinds == cur.layerKinds && next.fit == cur.fit && next.keepPitch == cur.keepPitch && next.keepTime == cur.keepTime && next.crossfade == cur.crossfade && next.bpm == cur.bpm && next.bars == cur.bars);
    proc.history.instrument (ins, what, merge); std::shared_ptr<const BreakLabState> made = std::make_shared<const BreakLabState> (next); curLab = made.get(); std::shared_ptr<const BreakLayers> follow;
    if (const auto& l = proc.song.instruments[(size_t) ins].layers; l != nullptr && slices) { auto q = std::make_shared<BreakLayers> (*l); q->hits = layerHits (src, next.points(), labKinds (src, next)); follow = std::move (q); }   // (PW.20: a marker moved, a hit called a kick by hand: its layers know at once)
    proc.withLock ([&] { std::swap (proc.song.instruments[(size_t) ins].lab, made); if (follow != nullptr) std::swap (proc.song.instruments[(size_t) ins].layers, follow); });
    cur = std::move (next); if (slices) curKinds = labKinds (src, cur); selectedMarker = juce::jlimit (0, (int) cur.slices.size() - 1, selectedMarker);
    if (heard && (hearing == Hearing::Pattern || (hear != nullptr && hear->what == Hearing::Pattern))) { renew = true; renewIn = 6; }
    changed (! merge);
}
void BreakPage::changed (bool all) { refresh(); repaint(); if (all && onChanged) onChanged(); }

void BreakPage::opened()
{
    // (the cursor's instrument; when that's empty, the first one with a sample)
    auto& st = proc.editorState; if (! proc.song.instruments[(size_t) instrument()].hasData()) for (int i = 0; i < kMaxInstruments; ++i) if (proc.song.instruments[(size_t) i].hasData()) { st.instrument = i; break; }
    grabKeyboardFocus(); status ("BREAK LAB: NOTHING HERE CHANGES THE SONG UNTIL YOU KEEP SLICES, SAVE NEW OR CHOP"); take(); refresh(); resized(); repaint();
}
void BreakPage::tick()
{
    // (UNDO, another instrument, a sample edited elsewhere, another block or track: the page follows)
    const int ins = instrument(); const auto& in = proc.song.instruments[(size_t) ins]; const auto now = juce::String (ins) + "/" + juce::String (proc.editorState.block) + "/" + juce::String (proc.editorState.track) + "/" + juce::String (in.name);
    if (now != shownAs || proc.songInstance != curSong || in.lab.get() != curLab || in.data.data() != curData || in.data.size() != curLength || in.slices != curSlices)
    { if ((ins != curIns || proc.songInstance != curSong) && (hearing != Hearing::None || hear != nullptr)) stopSound(); if (proc.songInstance != curSong && build != nullptr) dropBuild(); const bool sameSound = in.lab.get() == curLab && in.data.data() == curData; shownAs = now; take(); if (! sameSound && hearing == Hearing::Pattern) { renew = true; renewIn = 6; } refresh(); repaint(); }
    if (build != nullptr && build->finished()) takeBuild(); if (hear != nullptr && hear->finished()) takeHear();
    if (hear == nullptr && playPos() < 0 && hearing != Hearing::None) { feeding = false; hearing = Hearing::None; refresh(); repaint(); }   // (also when the song was stopped: a MIX preview stops with it)
    if (feeding && hearing == Hearing::Pattern) if (const float p = proc.player.uiFeedPeak.load(); p != peak) { peak = p; repaint (peakAt.getSmallestIntegerContainer()); }   // (PW.20: MIX is played live, so its PEAK is what has been heard since it started)
    // (PW.21, the review's finding A) the song plays this instrument on another track as well: its effects stay that track's, and the preview is heard there. Said, with the ways round it
    if (const int sh = feeding && hearing == Hearing::Pattern ? proc.player.uiFeedShared.load() : -1; sh != fedShared)
    {
        fedShared = sh; repaint(); if (sh >= 0) { const auto t = "TRACK " + juce::String (sh + 1); status (t + " PLAYS THIS INSTRUMENT TOO, SO THE PREVIEW IS HEARD THROUGH " + t + "'S MIXER STRIP - TO HEAR IT ON ITS OWN: STOP THE SONG, PRESS DRY, OR PREVIEW A COPY OF THE INSTRUMENT"); }
    }
    const int pos = playPos(); if (feeding && hearing == Hearing::Pattern && ! renew) { int t = 0, s = 0; songTempo (t, s); if (t != fedTempo || s != fedSpeed || proc.editorState.track != fedTrack) { renew = true; renewIn = 3; } }   // (the song's tempo, or another track: made for it)
    if (renew && --renewIn <= 0) { renew = false; if (hearing == Hearing::Pattern && ! isMouseButtonDownAnywhere()) playPattern(); else if (hearing == Hearing::Pattern) { renew = true; renewIn = 6; } }
    if (pos != lastPos && (hearing != Hearing::None || lastPos >= 0)) { repaint (wave.getSmallestIntegerContainer()); repaint (steps.getSmallestIntegerContainer()); } lastPos = pos;
}

// ---------------------------------------------------------------- picking
void BreakPage::setTab (int t) { tab = juce::jlimit (0, 3, t); refresh(); resized(); repaint(); }
void BreakPage::centreView() { const auto& s = state(); const double span = viewSpan(), len = std::max<double> (1.0, (double) source().data.size()); if (s.slices.empty()) { viewFrom = 0; return; } const double a = s.slices[(size_t) selectedMarker].at / len, b = (size_t) selectedMarker + 1 < s.slices.size() ? s.slices[(size_t) selectedMarker + 1].at / len : 1.0; if (zoom == 1) viewFrom = 0; else if (a < viewFrom || b > viewFrom + span || b - a > span) viewFrom = juce::jlimit (0.0, 1.0 - span, (a + std::min (b, a + span)) * 0.5 - span * 0.5); viewFrom = juce::jlimit (0.0, 1.0 - span, viewFrom); }
void BreakPage::pickSlice (int i) { const int n = (int) state().slices.size(); if (n == 0) return; selectedMarker = (i + n) % n; centreView(); refresh(); repaint(); }
void BreakPage::pickStep (int l) { step = juce::jlimit (0, state().patternLines() - 1, l); bar = step / 16; if (const auto& c = cur.pattern[(size_t) step]; played (c)) pickSlice (sliceForNote (c.note, (int) cur.slices.size())); status (stepText (step)); refresh(); repaint(); }
juce::String BreakPage::stepText (int l)
{
    const auto& c = state().pattern[(size_t) l]; const juce::String at = "BAR " + juce::String (l / 16 + 1) + ", STEP " + juce::String (l % 16 + 1) + ": "; if (c.isEmpty()) return at + "EMPTY - DOUBLE-CLICK PUTS SLICE " + two (selectedMarker + 1) + " HERE";
    auto fx = [] (int cmd, int v) { return cmd == 0 && v == 0 ? juce::String() : " " + juce::String::charToString ((juce::juce_wchar) (cmd < 10 ? '0' + cmd : cmd < 36 ? 'A' + cmd - 10 : '?')) + hex2 (v); };
    const int k = played (c) ? sliceForNote (c.note, (int) cur.slices.size()) : -1; return at + (k >= 0 ? "SLICE " + two (k + 1) + " " + (k < (int) curKinds.size() ? kindName (curKinds[(size_t) k]) : juce::String()) + ", NOTE " + juce::String (noteName (c.note)) : juce::String (c.note == kNoteOff ? "OFF" : "")) + fx (c.cmd, c.param) + fx (c.cmd2, c.param2);
}

// ---------------------------------------------------------------- slices
void BreakPage::sliceAuto()
{
    LabCut r; edit ("BREAK LAB: DETECT", false, [&r] (BreakLabState& s, const Instrument& in) { r = labDetect (in, s); }); if (cur.slices.empty()) return; if (r.slices == 0) r.slices = (int) cur.slices.size();
    int n[4] {}; for (auto k : curKinds) ++n[(int) k]; status (juce::String (r.slices) + " SLICES: " + count (n[0], "KICK") + ", " + count (n[1], "SNARE") + ", " + count (n[2], "HAT") + ", " + juce::String (n[3]) + " OTHER" + (r.locked > 0 ? " - " + juce::String (r.locked) + " LOCKED, LEFT WHERE THEY WERE" : juce::String())); centreView(); refresh(); repaint();
}
int BreakPage::addMarker (int pos)
{
    int got = -1; edit ("BREAK LAB: ADD SLICE", false, [&] (BreakLabState& s, const Instrument& in) { got = labAdd (in, s, pos); }); if (got < 0) { status ((int) cur.slices.size() >= kLabSlices ? "64 SLICES IS THE MOST" : "THERE'S A MARKER THERE ALREADY"); return -1; }
    pickSlice (got); status ("SLICE " + two (got + 1) + " ADDED, ON THE NEAREST ZERO CROSSING - THE PREVIEW'S NOTES PLAY WHAT THEY PLAYED"); return got;
}
bool BreakPage::deleteMarker (int i)
{
    if (i == 0) { status ("THE FIRST MARKER ALWAYS STAYS AT THE START"); return false; } if (i < 0 || i >= (int) state().slices.size()) return false; if (cur.slices[(size_t) i].lock) { status ("SLICE " + two (i + 1) + " IS LOCKED - UNLOCK IT FIRST"); return false; }
    bool ok = false; edit ("BREAK LAB: DELETE SLICE", false, [&] (BreakLabState& s, const Instrument& in) { ok = labRemove (in, s, i); }); if (ok) { pickSlice (std::max (0, i - 1)); status ("SLICE " + two (i + 1) + "'S MARKER IS GONE: ITS SOUND IS PART OF SLICE " + two (i)); } return ok;
}
bool BreakPage::moveMarker (int i, int pos) { bool ok = false; edit ("BREAK LAB: MOVE SLICE", true, [&] (BreakLabState& s, const Instrument& in) { ok = labMove (in, s, i, pos); }); return ok; }
float BreakPage::dialValue (int k)
{
    const auto& s = state(); if (s.slices.empty()) return dial[k]->defaultValue; const auto& h = s.slices[(size_t) selectedMarker];
    switch (k) { case 0: return (h.gain + 24) / 36; case 1: return (float) (h.pitch + 24) / 48; case 2: return std::log (h.stretch / 25.0f) / std::log (80.0f); case 3: return (float) (h.filter + 100) / 200; case 4: return (float) (h.bits - 4) / 12; case 5: return h.attack / 20; case 6: return h.decay / 100; case 7: return (h.cycle - 1) / 99; default: return s.crossfade / 20; }
}
static float dialNumber (int k, float v)
{
    switch (k) { case 0: return turn (v, -24, 12, 0.5f); case 1: return turn (v, -24, 24, 1); case 2: { const float x = 25.0f * std::pow (80.0f, juce::jlimit (0.0f, 1.0f, v)); const float st = x < 200 ? 1.0f : x < 500 ? 5.0f : 10.0f; return juce::jlimit (25.0f, 2000.0f, std::round (x / st) * st); } case 3: return turn (v, -100, 100, 1); case 4: return turn (v, 4, 16, 1); case 5: case 8: return turn (v, 0, 20, 0.5f); case 6: return turn (v, 0, 100, 1); default: return turn (v, 1, 100, 1); }
}
juce::String BreakPage::dialText (int k, float v)
{
    const float x = dialNumber (k, v); const auto n = (x > 0 && (k == 0 || k == 1) ? "+" : "") + juce::String (x, x == std::floor (x) ? 0 : 1);
    switch (k) { case 0: return n + " dB"; case 1: return n + " st"; case 3: return x == 0 ? juce::String ("OFF") : (x < 0 ? "LP " : "HP ") + juce::String (juce::roundToInt (std::abs (x))) + "%"; case 4: return n + " bit"; case 5: case 8: return n + " ms"; default: return n + "%"; }
}
void BreakPage::setDial (int k, float v)
{
    const int i = selectedMarker; const float x = dialNumber (k, v); const juce::String name = k == 8 ? "BREAK LAB: CROSSFADE" : "BREAK LAB: SLICE " + juce::String (i + 1) + " " + dial[k]->getLabel();
    edit (name, true, [=] (BreakLabState& s) { if (k == 8) { s.crossfade = x; return; } if (i >= (int) s.slices.size()) return; auto& h = s.slices[(size_t) i]; switch (k) { case 0: h.gain = x; break; case 1: h.pitch = (int) x; break; case 2: h.stretch = x; break; case 3: h.filter = (int) x; break; case 4: h.bits = (int) x; break; case 5: h.attack = x; break; case 6: h.decay = x; break; default: h.cycle = x; break; } });
}

// ---------------------------------------------------------------- hearing it
double BreakPage::workFor (int only)
{
    const auto& src = source(); double n = 0; for (int i = 0; i < (int) cur.slices.size(); ++i) { if (only >= 0 && i != only) continue; const auto& h = cur.slices[(size_t) i]; const double room = (i + 1 < (int) cur.slices.size() ? cur.slices[(size_t) i + 1].at : (int) src.data.size()) - h.at; const bool grains = h.length > 0 || h.stretch != 100.0f; n += room * 0.2 + (grains ? cur.keepTime && only < 0 ? room : room * labStretch (src, cur, i).used / 100.0 : 0.0); }
    return n * (src.dataR.empty() ? 1.0 : 2.0);
}
juce::String BreakPage::tooLongText() { const auto& src = source(); auto min = [] (double s) { return juce::String (s / 60.0, 1) + " MINUTES"; }; return "TOO LONG: THE BREAK WOULD LAST " + min (labSeconds (src, cur)) + ", AND " + min (labMostSeconds (src)) + " IS THE MOST - LESS STRETCH, OR KEEP TIME ON"; }
juce::String BreakPage::lengthText (int i, int length)
{
    const auto& src = source(); if (length == 0 || i < 0 || i >= (int) cur.slices.size()) return {}; auto s = cur; s.slices[(size_t) i].length = length; const auto r = labStretch (src, s, i); if (r.can()) return {};
    return r.asked < r.used ? "CAN'T BE REACHED: " + juce::String (r.asked, 1) + "% OF ITS LENGTH, AND 25% IS THE LEAST" : "CAN'T BE REACHED: " + juce::String (juce::roundToInt (r.asked)) + "% OF ITS LENGTH, AND 2000% IS THE MOST";
}
std::unique_ptr<BreakPage::Hear> BreakPage::hearJob (Hearing what, int slice)
{
    const auto& src = source(); if (cur.slices.empty()) { status ("NOTHING TO HEAR: INSTRUMENT " + hex2 (instrument() + 1) + " HAS NO SAMPLE"); return nullptr; } auto j = std::make_unique<Hear>(); j->song = proc.songInstance; j->ins = instrument(); j->what = what; j->slice = slice; j->src = src; j->src.lab.reset(); j->live = heardLayers(); j->kinds = curKinds; j->mix = throughMix; j->track = juce::jlimit (0, kMaxTracks - 1, proc.editorState.track); if (const auto* l = layerIn(); l != nullptr && audition == 1) j->layer = std::make_unique<Instrument> (*l);
    const auto& a = proc.song; auto& b = j->settings; b.tempo = a.tempo; b.speed = a.speed; b.antiClick = a.antiClick; b.noteRelease = a.noteRelease; b.noteTimingLegacy = a.noteTimingLegacy; b.lateLevelLegacy = a.lateLevelLegacy; b.grooveKind = a.grooveKind; b.grooveAmount = a.grooveAmount; std::copy (std::begin (a.trackPan), std::end (a.trackPan), std::begin (b.trackPan)); std::copy (std::begin (a.trackChannel), std::end (a.trackChannel), std::begin (b.trackChannel)); b.numTracks = a.numTracks; if (j->mix) songTempo (b.tempo, b.speed);
    j->state = cur; j->opts = proc.player.options; j->rate = proc.getSampleRate() > 8000 ? proc.getSampleRate() : 48000.0; return j;
}
void BreakPage::startHear (Hearing what, int slice)
{
    RenderJob::release (std::move (hear), 0); if (what != Hearing::Slice && ! state().slices.empty() && labSeconds (source(), cur) > labMostSeconds (source()) * 1.001) { status (tooLongText()); if (hearing != Hearing::None) stopSound(); return; } hear = hearJob (what, slice); if (hear == nullptr) return; const bool big = workFor (what == Hearing::Slice ? slice : -1) > threadFrom; if (big && hearing == Hearing::None) status ("MAKING IT - STOP CANCELS"); hear->go (! big); if (! big) takeHear(); else refresh();
}
void BreakPage::takeHear()
{
    auto j = std::move (hear); if (j == nullptr) return; if (j->stopAsked() || ! still (j->ins, j->song)) { refresh(); return; }   // (another instrument or project by now: not heard)
    if (! j->ok) { status (j->tooLong && j->what == Hearing::Slice ? "TOO LONG: SLICE " + two (j->slice + 1) + " WOULD LAST MORE THAN 10 MINUTES - LESS STRETCH" : j->tooLong ? tooLongText() : "THE PREVIEW COULDN'T BE MADE" + (j->problem.isEmpty() ? juce::String() : ": " + j->problem)); if (hearing != Hearing::None && j->what == Hearing::Pattern) stopSound(); refresh(); return; }
    if (j->feed == nullptr || j->feed->player == nullptr) peak = j->peak; if (j->what != Hearing::Pattern && hearing == Hearing::Pattern) stopHeard();
    if (j->feed != nullptr)
    {
        if (! feeding && hearing != Hearing::None) stopHeard(); const bool on = feeding && hearing == Hearing::Pattern && j->what == Hearing::Pattern; playedPoints = j->points; hearLines = j->lines; hearLength = j->loop; turned = 0; fedTrack = j->track; fedTempo = j->settings.tempo; fedSpeed = j->settings.speed;
        proc.startFeed (std::move (j->feed), on); feeding = true; hearing = j->what; if (! on && j->what == Hearing::Pattern && proc.player.isPlaying()) status ("THE PREVIEW PLAYS ON TRACK " + juce::String (j->track + 1) + " IN PLACE OF ITS NOTES - THEY COME BACK WHEN IT STOPS"); refresh(); repaint(); return;
    }
    if (feeding) stopHeard(); auto a = std::make_unique<PaulaProcessor::PreviewAudio> (std::move (j->audio)); const bool again = j->what == Hearing::Pattern && hearing == Hearing::Pattern; playedPoints = j->points; hearLines = j->lines; hearLength = j->loop;
    if (j->what == Hearing::Pattern) { const int len = (int) a->left.size(), at = again ? std::max (0, proc.previewPos.load()) : 0; turned = again ? (int) (((juce::int64) at + turned) % len) : 0; if (turned > 0) for (auto* c : { &a->left, &a->right }) if (! c->empty()) std::rotate (c->begin(), c->begin() + turned, c->end()); }
    auto old = proc.startPreview (std::move (a), 0, -1, j->what == Hearing::Pattern); hearing = j->what; refresh();
}
bool BreakPage::soundReady (Hearing what, int slice, PaulaProcessor::PreviewAudio& a) { auto j = hearJob (what, slice); if (j == nullptr) return false; j->go (true); if (j->tooLong) status (tooLongText()); a = std::move (j->audio); if (j->feed != nullptr) { a.left = j->feed->l; a.right = j->feed->r; a.rate = j->rate; } return j->ok; }   // (MIX: as it goes into the instrument's chain; a pattern there is played live - nothing made)
void BreakPage::playSlot (int s)
{
    if (layers().slot[(size_t) s].sample == nullptr) { status (juce::String (layerSlotName (s)) + " IS EMPTY - BROWSE LOADS ONE"); return; } RenderJob::release (std::move (hear), 0); const int was = std::exchange (audition, 2), at = std::exchange (slotNow, s); hear = hearJob (Hearing::Slice, 0); audition = was; slotNow = at; if (hear == nullptr) return; hear->alone = s; hear->layer.reset(); auto l = std::make_shared<BreakLayers> (*hear->live); l->slot[(size_t) s].on = true; hear->live = l; hear->go (true); takeHear();
}
void BreakPage::playBreak() { startHear (Hearing::Break, -1); }
void BreakPage::playSlice (int i) { startHear (Hearing::Slice, i); }
void BreakPage::playPattern() { if (! anyNotes (state())) { status ("THE PREVIEW IS EMPTY - WRITE BEAT FILLS IT"); if (hearing == Hearing::Pattern) stopSound(); return; } startHear (Hearing::Pattern, -1); }
void BreakPage::stopSound() { renew = false; const bool was = hear != nullptr; RenderJob::release (std::move (hear), 0); if (was && hearing == Hearing::None) status ("STOPPED"); if (hearing != Hearing::None) stopHeard(); refresh(); repaint(); }

// ---------------------------------------------------------------- the pattern
bool BreakPage::anyNotes (const BreakLabState& s) const { for (int l = 0; l < s.patternLines(); ++l) if (played (s.pattern[(size_t) l])) return true; return false; }
void BreakPage::writeBeat() { LabReport r; const auto k = kinds(); const auto s1 = seed = seed * 2654435761u + 7919u; edit ("BREAK LAB: WRITE BEAT", false, [&] (BreakLabState& s) { r = labWriteBeat (s, k, s1); s.canRevert = false; }); if (! cur.slices.empty()) status (juce::String (beatStyleName (cur.style)) + ": " + juce::String (r.text()) + " - AGAIN FOR ANOTHER, UNDO GOES BACK"); }
void BreakPage::mutate() { LabReport r; const auto k = kinds(); const auto s1 = seed = seed * 2654435761u + 104729u; edit ("BREAK LAB: MUTATE", false, [&] (BreakLabState& s) { r = labMutate (s, k, s1); s.canRevert = false; }); if (! cur.slices.empty()) status ("MUTATE: " + juce::String (r.text())); }
void BreakPage::rerollBar() { LabReport r; const auto k = kinds(); const auto s1 = seed = seed * 2654435761u + 15485863u; const int b = bar; edit ("BREAK LAB: RE-ROLL BAR " + juce::String (b + 1), false, [&] (BreakLabState& s) { r = labRerollBar (s, k, b, s1); s.canRevert = false; }); if (! cur.slices.empty()) status ("BAR " + juce::String (b + 1) + " AGAIN: " + juce::String (r.text())); }
void BreakPage::copyBar() { const auto& s = state(); std::copy_n (s.pattern.begin() + bar * 16, 16, barClip.begin()); haveBar = true; status ("BAR " + juce::String (bar + 1) + " COPIED"); refresh(); }
void BreakPage::pasteBar() { if (! haveBar) return; const int b = bar; edit ("BREAK LAB: PASTE BAR", false, [&] (BreakLabState& s) { std::copy (barClip.begin(), barClip.end(), s.pattern.begin() + b * 16); s.canRevert = false; }); status ("PASTED OVER BAR " + juce::String (b + 1)); }
void BreakPage::applyTool()
{
    if (state().slices.empty()) return; const int t = cur.tool; const auto k = kinds(); const auto s1 = seed = seed * 2654435761u + 31u; std::array<Cell, kLabLines> other {}; const std::array<Cell, kLabLines>* to = nullptr; const auto& ask = cur.ask[(size_t) t];
    if (t == (int) LabTool::Morph)
    {
        if (ask[2] == 1)
        {
            const auto& b = proc.song.blocks[(size_t) proc.song.safeBlock (proc.editorState.block)]; const int tr = proc.editorState.track, me = instrument() + 1; int on = 0, n = 0; for (int l = 0; l < std::min (b.lines, kLabLines); ++l) { auto c = b.at (l, tr); if (c.instr != 0) on = c.instr; if (played (c) && on != me) continue; if (c.instr != 0) c.instr = 1; n += played (c); other[(size_t) l] = c; }
            if (n == 0) { status ("TRACK " + juce::String (tr + 1) + " HAS NO NOTES OF THIS INSTRUMENT TO MORPH INTO"); return; } for (int l = b.lines; l < kLabLines && b.lines > 0; ++l) other[(size_t) l] = other[(size_t) (l % b.lines)];
        }
        else { auto s = cur; if (ask[2] == 0) { labAsPlayed (source(), s); const int n = s.patternLines(); for (int l = n; l < kLabLines; ++l) s.pattern[(size_t) l] = s.pattern[(size_t) (l % n)]; } else labWriteBeat (s, k, s1 ^ 0x5bd1e995u); other = s.pattern; }
        to = &other;
    }
    LabChange r; const int ticks = std::max (1, proc.song.speed); const auto was = cur.pattern; edit (juce::String ("BREAK LAB: ") + labToolName (t), false, [&] (BreakLabState& s) { r = labApplyTool (s, k, ticks, s1, to); });
    if (r.refused) status (juce::String (labToolName (t)) + " WOULD PUT TWO HITS ON ONE LINE: NOTHING WAS CHANGED"); else if (cur.pattern == was) status (juce::String (labToolName (t)) + ": NOTHING CHANGED THIS TIME");
    else status (juce::String (labToolName (t)) + ": " + count (r.notes, "NOTE") + (r.noRoom > 0 ? " - " + juce::String (r.noRoom) + " LEFT AS THEY WERE: BOTH THEIR EFFECTS ARE IN USE" : juce::String()) + " - REVERT OR UNDO GOES BACK"); resized();
}

// ---------------------------------------------------------------- the groove
std::vector<std::pair<juce::String, LabGroove>> BreakPage::savedGrooves() const
{
    std::vector<std::pair<juce::String, LabGroove>> out; for (const auto& l : juce::StringArray::fromLines (prefs().getValue ("breakLabGrooves"))) { const auto name = l.upToFirstOccurrenceOf ("\t", false, false); const auto v = juce::StringArray::fromTokens (l.fromFirstOccurrenceOf ("\t", false, false), " ", ""); if (v.size() != 33 || out.size() >= 4) continue; LabGroove g; for (int k = 0; k < 16; ++k) { g.late[(size_t) k] = (uint8_t) juce::jlimit (0, 99, v[k].getIntValue()); g.accent[(size_t) k] = (uint8_t) juce::jlimit (1, 200, v[16 + k].getIntValue()); } g.heard = (uint16_t) v[32].getIntValue(); out.push_back ({ name, g }); } return out;
}
void BreakPage::saveGroove()
{
    if (! state().grooveTaken) { status ("THERE IS NO GROOVE TO SAVE YET - GET GROOVE FIRST"); return; } auto have = savedGrooves(); juce::StringArray n; for (int k = 0; k < 4; ++k) n.add (juce::String (k + 1) + ": " + (k < (int) have.size() ? "REPLACE " + have[(size_t) k].first : juce::String ("EMPTY"))); while (n.size() > (int) have.size() + 1) n.remove (n.size() - 1);
    const juce::String name = juce::String (proc.song.instruments[(size_t) instrument()].name).toUpperCase().replaceCharacters ("\t\r\n", "   ").trim().substring (0, 24); const auto g = cur.groove;
    choose ("SAVE THE GROOVE IN WHICH PLACE?", n, -1, [this, have, name, g] (int k) mutable
    {
        const std::pair<juce::String, LabGroove> e { name.isEmpty() ? juce::String ("GROOVE ") + juce::String (k + 1) : name, g }; if (k < (int) have.size()) have[(size_t) k] = e; else have.push_back (e); juce::StringArray lines;
        for (const auto& [nm, v] : have) { juce::String l = nm + "\t"; for (auto x : v.late) l << (int) x << " "; for (auto x : v.accent) l << (int) x << " "; lines.add (l + juce::String ((int) v.heard)); } prefs().setValue ("breakLabGrooves", lines.joinIntoString ("\n")); prefs().saveIfNeeded(); status ("GROOVE SAVED: " + e.first + " - IT IS IN THE GROOVE LIST OF EVERY SONG"); refresh();
    });
}
void BreakPage::applyGroove()
{
    const auto& s = state(); if (! s.grooveTaken) { status ("THERE IS NO GROOVE YET - GET GROOVE, OR PICK ONE FROM THE LIST"); return; } if (! s.grooveTiming && ! s.grooveVolume) { status ("TIMING AND VOLUME ARE BOTH OFF: THE GROOVE HAS NOTHING TO DO"); return; }
    const int ins = instrument(); juce::Component::SafePointer<BreakPage> safe (this); auto said = [] (const LabChange& r) { return count (r.notes, "NOTE") + (r.noRoom > 0 ? " - " + juce::String (r.noRoom) + " LEFT AS THEY WERE: BOTH THEIR EFFECTS ARE IN USE" : juce::String()) + " - UNDO GOES BACK"; };
    if (! s.grooveAll)
    {
        auto trial = s.pattern; const auto r = labApplyGroove (trial.data(), 1, s.patternLines(), s.groove, s.grooveAmount, s.grooveTiming, s.grooveVolume); auto now = [safe, ins, id = proc.songInstance, said] { if (! safe || ! safe->still (ins, id)) return; LabChange d; safe->edit ("BREAK LAB: GROOVE ON THE PREVIEW", false, [&d] (BreakLabState& q) { q.before = q.pattern; q.canRevert = true; d = labApplyGroove (q.pattern.data(), 1, q.patternLines(), q.groove, q.grooveAmount, q.grooveTiming, q.grooveVolume); }); safe->status ("GROOVE ON THE PREVIEW: " + said (d)); };
        if (r.refused) { status ("THE GROOVE WOULD PUT TWO HITS ON ONE LINE: NOTHING WAS CHANGED"); return; } if (r.timed == 0) { now(); return; }
        showMenu (count (r.timed, "NOTE") + (r.timed == 1 ? " HAS" : " HAVE") + " TIMING OF " + (r.timed == 1 ? "ITS" : "THEIR") + " OWN", { { "REPLACE IT WITH THE GROOVE'S (UNDO BRINGS IT BACK)", now }, { "CANCEL", [] {} } }); return;
    }
    const int blk = proc.song.safeBlock (proc.editorState.block); auto lay = [safe, ins, blk] (Block& b, int tracks, const BreakLabState& q) { juce::ignoreUnused (safe, ins, blk); LabChange all; for (int t = 0; t < tracks; ++t) { const auto r = labApplyGroove (&b.at (0, t), (int) (&b.at (1, 0) - &b.at (0, 0)), b.lines, q.groove, q.grooveAmount, q.grooveTiming, q.grooveVolume); all.notes += r.notes; all.noRoom += r.noRoom; all.timed += r.timed; all.refused = all.refused || r.refused; } return all; };
    auto trial = std::make_unique<Block> (proc.song.blocks[(size_t) blk]); if (trial->lines < 2) { status ("THIS BLOCK HAS ONE LINE: NOTHING TO GROOVE"); return; } const auto r = lay (*trial, proc.song.numTracks, s); if (r.notes == 0) { status ("BLOCK " + juce::String (blk).paddedLeft ('0', 3) + " HAS NO NOTES FOR THE GROOVE TO MOVE"); return; }
    auto now = [safe, ins, id = proc.songInstance, blk, lay, said] { if (! safe || ! safe->still (ins, id) || blk >= (int) safe->proc.song.blocks.size()) return; auto& p = safe->proc; const auto q = safe->state(); p.history.block (blk, "BREAK LAB: GROOVE ON ALL TRACKS"); LabChange d; p.withLock ([&] { d = lay (p.song.blocks[(size_t) blk], p.song.numTracks, q); }); safe->changed(); safe->status ("GROOVE ON ALL TRACKS OF BLOCK " + juce::String (blk).paddedLeft ('0', 3) + ": " + said (d)); };
    showMenu ("THIS CHANGES THE SONG: " + count (r.notes, "NOTE") + " ON ALL TRACKS OF BLOCK " + juce::String (blk).paddedLeft ('0', 3) + (r.timed > 0 ? ", " + juce::String (r.timed) + " WITH TIMING OF THEIR OWN" : juce::String()), { { r.timed > 0 ? "APPLY, REPLACING THEIR OWN TIMING (UNDO BRINGS IT BACK)" : "APPLY (UNDO BRINGS IT BACK)", now }, { "CANCEL", [] {} } });
}

// ---------------------------------------------------------------- into the song
int BreakPage::songNotes (int ins) const
{
    // (a note without an instrument number counts as the last one above it on its track; LAYER plays the notes of the track it takes)
    const auto& song = proc.song; const auto& me = song.instruments[(size_t) ins]; int n = 0;
    for (const auto& b : song.blocks) for (int t = 0; t < kMaxTracks; ++t) { int on = 0; for (int l = 0; l < b.lines; ++l) { const auto& c = b.at (l, t); if (c.instr != 0) on = c.instr; n += played (c) && (on == ins + 1 || (me.layered() && me.layerFrom == t)); } } return n;
}
BreakLabState BreakPage::carried (const BreakLabState& s, const Instrument& made) const
{
    auto n = s; n.length = (int) made.data.size(); n.kept = made.slices; n.layer = -1; n.crossfade = 1.0f; n.bpm = 0; for (size_t k = 0; k < n.slices.size(); ++k) { n.slices[k].reset(); n.slices[k].at = k < made.slices.size() ? made.slices[k] : 0; } n.slices.resize (std::min (n.slices.size(), made.slices.size())); n.canRevert = false; return n;
}
bool BreakPage::keepSlices (bool ask)
{
    source(); if (cur.slices.empty()) { status ("THERE IS NO SAMPLE HERE TO SLICE"); return false; } const int ins = instrument(); const auto p = cur.points(); juce::Component::SafePointer<BreakPage> safe (this);
    auto now = [safe, ins, id = proc.songInstance, p] { if (! safe || ! safe->still (ins, id)) return; auto& pr = safe->proc; safe->take(); auto next = safe->cur; next.kept = p; std::shared_ptr<const BreakLabState> lab = std::make_shared<const BreakLabState> (next); auto pts = p; pr.history.instrument (ins, "BREAK LAB: KEEP SLICES");
        pr.withLock ([&] { auto& w = pr.song.instruments[(size_t) ins]; stretch::restore (w); w.slices.swap (pts); w.sliceKeys = true; w.lab.swap (lab); }); safe->changed(); safe->status (count ((int) p.size(), "SLICE") + " KEPT ON INSTRUMENT " + hex2 (ins + 1) + ": C-3 PLAYS THE FIRST" + (next.edited() || next.layered() ? " - THEIR SETTINGS STAY HERE, SAVE NEW MAKES THEM A SOUND" : "")); };
    const auto& in = source(); if (in.slices == p && in.sliceKeys) { status ("THE INSTRUMENT HAS THESE SLICES ALREADY"); return true; } const int n = songNotes (ins); if (! ask || n == 0) { now(); return true; }
    // (PW.19 review, A) also when its notes don't play slices yet: from then on each would play one, in place of the whole sample at its pitch
    showMenu (count (n, "NOTE") + " IN THE SONG " + (in.sliceKeys ? juce::String (n == 1 ? "PLAYS" : "PLAY") + " THIS INSTRUMENT'S SLICES AS THEY WERE" : juce::String (n == 1 ? "PLAYS" : "PLAY") + " THIS INSTRUMENT'S WHOLE SAMPLE, NOT SLICES"), { { in.sliceKeys ? "KEEP THE NEW ONES: THOSE NOTES PLAY THE NEW SLICES" : "KEEP THEM: EACH OF THOSE NOTES WILL PLAY ONE SLICE INSTEAD", now }, { "LEAVE THE INSTRUMENT, MAKE A NEW ONE WITH THEM", [safe] { if (safe) safe->saveNew (false); } }, { "CANCEL", [] {} } }); return false;
}
int BreakPage::saveNew (bool ask)
{
    if (! ask || ! layers().any()) return saveAs (false); const int ins = instrument(); juce::Component::SafePointer<BreakPage> safe (this); auto go = [safe, ins, id = proc.songInstance] (bool bake) { if (safe && safe->still (ins, id)) safe->saveAs (false, {}, {}, bake); };
    showMenu ("SAVE NEW: WHAT ABOUT THE LIVE LAYERS?", { { "KEEP THEM LIVE: A NEW INSTRUMENT WITH THE SAME LAYERS, STILL YOURS TO CHANGE", [go] { go (false); } }, { "BAKE THEM IN: ONE ORDINARY SAMPLE, CLOSE TO IT, NOT EXACTLY IT (SEE THE MANUAL)", [go] { go (true); } }, { "CANCEL", [] {} } }); return -1;
}
bool BreakPage::still (int ins, uint64_t song) const { return proc.songInstance == song && instrument() == ins; }
BreakPage::AskRef BreakPage::asking (bool place, int more, bool phrase)
{
    const auto& src = source(); auto a = std::make_shared<Ask>(); const auto& st = proc.editorState; a->song = proc.songInstance; a->ins = instrument(); a->lab = proc.song.instruments[(size_t) a->ins].lab; a->s = cur; a->kinds = curKinds; a->placed = placedText; a->place = place; a->more = more; a->phrase = phrase;
    a->lines = cur.fit && ! cur.slices.empty() ? labLines (src, cur) : 0; a->mode = cur.fit && cur.keepPitch ? std::max (1, src.stretchMode) : 0; a->block = proc.song.safeBlock (st.block); a->track = st.track; a->seqPos = st.seqPos; a->sequence = proc.song.sequence; a->blocks = (int) proc.song.blocks.size();
    const auto& b = proc.song.blocks[(size_t) a->block]; a->length = b.lines; for (int l = 0; l < b.lines; ++l) a->column.push_back (b.at (l, a->track)); return a;
}
juce::String BreakPage::gone (const Ask& a) const
{
    const auto& song = proc.song; if (proc.songInstance != a.song) return "ANOTHER PROJECT WAS OPENED MEANWHILE"; if (song.instruments[(size_t) a.ins].lab != a.lab) return "THE BREAK WAS CHANGED MEANWHILE";
    if (a.place && ! a.phrase)
    {
        if ((int) song.blocks.size() != a.blocks || song.sequence != a.sequence || a.track >= song.numTracks) return "THE SONG'S BLOCKS WERE CHANGED MEANWHILE"; const auto& b = song.blocks[(size_t) a.block]; bool same = b.lines == a.length; for (int l = 0; l < a.length && same; ++l) same = b.at (l, a.track) == a.column[(size_t) l]; if (! same) return "TRACK " + juce::String (a.track + 1) + " WAS CHANGED MEANWHILE";
    }
    if ((int) song.blocks.size() + a.more > kMaxBlocks) return "NO ROOM FOR MORE BLOCKS (256 IS THE MOST)"; return {};
}
void BreakPage::dropBuild() { if (build == nullptr) return; RenderJob::release (std::move (build), 0); status ("CANCELLED - NOTHING WAS SAVED"); refresh(); }
int BreakPage::saveAs (bool quiet, std::function<void (int)> then, AskRef from, bool bake)
{
    const auto& src = source(); if (cur.slices.empty()) { status ("THERE IS NO SAMPLE HERE TO SAVE"); return -1; } if (firstFreeInstrument (proc.song) < 0) { status ("ALL 63 INSTRUMENTS ARE IN USE"); return -1; } if (build != nullptr) { status ("STILL MAKING THE LAST ONE - STOP CANCELS IT"); return -1; }
    if (labSeconds (src, cur) > labMostSeconds (src) * 1.001) { status (tooLongText() + " - NOTHING WAS SAVED"); return -1; }
    build = std::make_unique<Build>(); auto& j = *build; j.from = from != nullptr ? std::move (from) : asking (false); j.quiet = quiet; j.then = std::move (then); j.src = src; j.bake = bake; j.state = j.from->s; if (const auto* l = layerIn()) j.layer = std::make_unique<Instrument> (*l);
    const bool big = workFor (-1) > threadFrom; if (big) status ("MAKING THE NEW INSTRUMENT - STOP CANCELS"); j.go (! big); if (! big) return takeBuild(); refresh(); return -1;
}
int BreakPage::takeBuild()
{
    auto j = std::move (build); if (j == nullptr || j->stopAsked()) return -1; refresh(); auto& made = j->made; const int ins = j->from->ins; auto why = gone (*j->from); if (why.isEmpty()) { const auto& in = proc.song.instruments[(size_t) ins]; if ((in.stretchSrc.empty() ? in.data : in.stretchSrc.data) != j->src.data) why = "THE SAMPLE WAS CHANGED MEANWHILE"; }
    if (why.isNotEmpty()) { status (why + ": NOTHING WAS SAVED OR WRITTEN"); return -1; } if (! made.hasData()) { status ("THERE WAS NOTHING TO SAVE"); return -1; } const int to = firstFreeInstrument (proc.song); if (to < 0) { status ("ALL 63 INSTRUMENTS ARE IN USE"); return -1; }
    auto name = juce::String (made.name).trim(); made.name = (name.isEmpty() ? juce::String ("BREAK") : name.substring (0, 26)).toStdString() + " LAB"; made.lab = std::make_shared<const BreakLabState> (carried (j->state, made));
    bool effects = false; for (const auto& f : proc.song.mixer.inst[ins]) effects = effects || f.type != FxType::None; if (effects) proc.history.wholeSong ("BREAK LAB: SAVE NEW"); else proc.history.instrument (to, "BREAK LAB: SAVE NEW");
    proc.withLock ([&] { std::swap (proc.song.instruments[(size_t) to], made); if (effects) copyInstrumentProcessing (proc.song, ins, to); }); if (effects) proc.updateMixerEffects(); changed();
    if (! j->quiet) status ("SAVED AS INSTRUMENT " + hex2 (to + 1) + ", " + count ((int) proc.song.instruments[(size_t) to].slices.size(), "SLICE") + (j->bake ? ", LAYERS BAKED IN" : proc.song.instruments[(size_t) to].layers != nullptr ? ", LAYERS LIVE" : "") + (j->lower < -0.05f ? " - TURNED DOWN " + juce::String (-j->lower, 1) + " DB SO IT DOESN'T CLIP" : juce::String()) + " - " + hex2 (ins + 1) + " IS AS IT WAS"); if (j->then) j->then (to); return to;
}
// the instrument itself ready for the preview's notes: its slices, and FIT TO TEMPO as it is here
void BreakPage::commit (const Ask& a)
{
    const auto p = a.s.points(); const auto& in = proc.song.instruments[(size_t) a.ins]; if ((in.stretchSrc.empty() ? in.slices : in.stretchSrc.slices) == p && in.sliceKeys && in.syncLines == a.lines && in.stretchMode == a.mode) return;
    auto next = a.s; next.kept = p; std::shared_ptr<const BreakLabState> lab = std::make_shared<const BreakLabState> (next); auto pts = p; proc.history.instrument (a.ins, "BREAK LAB: SLICES FOR THE NOTES");
    proc.withLock ([&] { auto& w = proc.song.instruments[(size_t) a.ins]; stretch::restore (w); w.slices.swap (pts); w.sliceKeys = true; w.syncLines = a.lines; w.stretchMode = a.mode; w.lab.swap (lab); }); take();
}
void BreakPage::questions (const juce::String& what, bool ask, AskRef a, std::function<void (int)> then)
{
    const int ins = a->ins; juce::Component::SafePointer<BreakPage> safe (this);
    auto plain = [safe, a, then] { if (! safe) return; if (const auto why = safe->gone (*a); why.isNotEmpty()) { safe->status (why + ": NOTHING WAS WRITTEN"); return; } safe->commit (*a); then (a->ins); };
    auto fresh = [safe, a, then] { if (! safe) return; if (const auto why = safe->gone (*a); why.isNotEmpty() || ! safe->still (a->ins, a->song)) { safe->status ((why.isEmpty() ? juce::String ("ANOTHER INSTRUMENT WAS PICKED MEANWHILE") : why) + ": NOTHING WAS WRITTEN"); return; } safe->saveAs (true, then, a); };
    const auto& src = source(); const bool same = src.slices == cur.points() && src.sliceKeys && src.syncLines == a->lines && (src.stretchMode > 0) == (cur.fit && cur.keepPitch); const int n = same ? 0 : songNotes (ins);
    if (cur.edited() || layerIn() != nullptr)
    {
        if (! ask) { fresh(); return; }
        showMenu (what + ": NOTES CAN'T PLAY THE SLICES' SETTINGS" + (layerIn() != nullptr ? " OR THE LAYER" : ""), { { "SAVE THE BREAK AS IT IS HEARD AS A NEW INSTRUMENT, AND USE IT", fresh }, { "USE THE PLAIN SLICES" + (n > 0 ? " (" + count (n, "NOTE") + " OF THE SONG WILL PLAY DIFFERENTLY)" : juce::String()), plain }, { "CANCEL", [] {} } }); return;
    }
    if (! ask || n == 0) { plain(); return; }
    showMenu (count (n, "NOTE") + " IN THE SONG ALREADY PLAY" + (n == 1 ? "S" : "") + " THIS INSTRUMENT: ITS SLICES OR FIT TO TEMPO WOULD CHANGE UNDER THEM", { { "USE A NEW INSTRUMENT: THOSE NOTES STAY AS THEY ARE", fresh }, { "CHANGE THIS ONE", plain }, { "CANCEL", [] {} } });
}
bool BreakPage::chopHere (bool ask)
{
    if (! anyNotes (state())) { status (cur.slices.empty() ? "THERE IS NO BREAK HERE TO CHOP" : "THE PREVIEW IS EMPTY - WRITE BEAT FILLS IT"); return false; }
    auto a = asking (true); const auto plan = labPlanWrite (proc.song, cur, a->ins, a->block, a->track); juce::Component::SafePointer<BreakPage> safe (this); const juce::String where = "TRACK " + juce::String (a->track + 1) + " OF BLOCK " + juce::String (a->block).paddedLeft ('0', 3);
    auto go = [safe, a, ask, where] (bool replace)
    {
        if (! safe) return; if (! safe->still (a->ins, a->song)) { safe->status ("ANOTHER INSTRUMENT OR PROJECT WAS PICKED MEANWHILE: NOTHING WAS WRITTEN"); return; }
        safe->questions ("CHOP HERE", ask, a, [safe, a, replace, where] (int to)
        {
            if (! safe) return; auto& p = safe->proc; p.history.block (a->block, "BREAK LAB: CHOP HERE"); LabWrite w; p.withLock ([&] { w = labWriteInto (p.song, a->s, to, (int) p.song.instruments[(size_t) to].slices.size(), a->block, a->track, replace); }); safe->changed();
            safe->status (count (w.hits, "HIT") + " OF INSTRUMENT " + hex2 (to + 1) + " ON " + where + (w.left > 0 ? " - " + juce::String (w.left) + " LEFT OUT: THEIR LINES ARE IN USE" : juce::String()) + (p.song.blocks[(size_t) a->block].lines < a->s.patternLines() ? " - THE BLOCK IS SHORTER THAN THE PREVIEW: ITS END ISN'T THERE" : "") + (a->placed.isNotEmpty() ? " - " + a->placed : juce::String()));
        });
    };
    if (! ask || plan.own + plan.others == 0) { go (true); return true; }
    showMenu (where + " HAS " + count (plan.own + plan.others, "LINE") + " IN USE" + (plan.others > 0 ? ", " + juce::String (plan.others) + " NOT THIS INSTRUMENT'S" : juce::String()), { { "REPLACE THE WHOLE TRACK IN THIS BLOCK (UNDO BRINGS IT BACK)", [go] { go (true); } }, { "ONLY WHERE IT IS EMPTY (" + count (plan.left, "HIT") + " LEFT OUT)", [go] { go (false); } }, { "CANCEL", [] {} } }); return false;
}
int BreakPage::makeBlock (bool ask)
{
    if (! anyNotes (state())) { status (cur.slices.empty() ? "THERE IS NO BREAK HERE TO MAKE A BLOCK OF" : "THE PREVIEW IS EMPTY - WRITE BEAT FILLS IT"); return -1; } if (proc.song.blocks.size() >= (size_t) kMaxBlocks) { status ("THE SONG HAS 256 BLOCKS ALREADY"); return -1; }
    auto made = std::make_shared<int> (-1); auto a = asking (true, 1); juce::Component::SafePointer<BreakPage> safe (this); questions ("MAKE BLOCK", ask, a, [safe, a, made] (int to)
    {
        if (! safe) return; auto& p = safe->proc; auto& st = p.editorState; const bool here = st.seqPos == a->seqPos && p.song.safeBlock (st.block) == a->block; p.history.structure ("BREAK LAB: MAKE BLOCK"); int nb = -1, at = 0; auto fresh = std::make_unique<Block>(); fresh->lines = std::max (64, a->s.patternLines());
        p.withLock ([&] { p.song.blocks.push_back (std::move (*fresh)); nb = (int) p.song.blocks.size() - 1; at = juce::jlimit (0, (int) p.song.sequence.size(), a->seqPos + 1); p.song.sequence.insert (p.song.sequence.begin() + at, nb); if (here) { st.seqPos = at; st.block = nb; } else if (st.seqPos >= at) ++st.seqPos; labWriteInto (p.song, a->s, to, (int) p.song.instruments[(size_t) to].slices.size(), nb, a->track, true); });
        safe->changed(); safe->status ("NEW BLOCK " + juce::String (nb).paddedLeft ('0', 3) + " AT POSITION " + juce::String (at).paddedLeft ('0', 3) + ": INSTRUMENT " + hex2 (to + 1) + " ON TRACK " + juce::String (a->track + 1)); *made = nb;
    }); return *made;
}
int BreakPage::toPhrase (bool ask)
{
    if (! anyNotes (state())) { status (cur.slices.empty() ? "THERE IS NO BREAK HERE TO MAKE A PHRASE OF" : "THE PREVIEW IS EMPTY - WRITE BEAT FILLS IT"); return -1; } if (proc.song.blocks.size() >= (size_t) kMaxBlocks) { status ("THE SONG HAS 256 BLOCKS ALREADY"); return -1; }
    auto made = std::make_shared<int> (-1); auto a = asking (true, 1, true); juce::Component::SafePointer<BreakPage> safe (this); if ((int) proc.song.instruments[(size_t) a->ins].phrases.size() >= kMaxPhrases && ! cur.edited() && layerIn() == nullptr) { status ("16 PHRASES IS THE MOST AN INSTRUMENT CAN HAVE"); return -1; }
    questions ("TO PHRASE", ask, a, [safe, a, made] (int to)
    {
        if (! safe) return; auto& p = safe->proc; if ((int) p.song.instruments[(size_t) to].phrases.size() >= kMaxPhrases) { safe->status ("16 PHRASES IS THE MOST AN INSTRUMENT CAN HAVE"); return; } const auto& s = a->s; const int ns = (int) p.song.instruments[(size_t) to].slices.size(), was = (int) s.slices.size(); auto b = std::make_unique<Block>(); b->lines = s.patternLines();
        for (int l = 0; l < b->lines; ++l) { auto c = s.pattern[(size_t) l]; c.instr = 0; if (played (c) && ns != was) c.note = (uint8_t) noteForSlice (sliceForNote (c.note, was), ns); b->at (l, 0) = c; } int k = -1; p.history.instrument (to, "BREAK LAB: TO PHRASE");
        p.withLock ([&] { p.song.blocks.push_back (std::move (*b)); Phrase f; f.block = (int) p.song.blocks.size() - 1; f.lpb = 4; f.transpose = false; auto& v = p.song.instruments[(size_t) to].phrases; v.push_back (f); k = (int) v.size() - 1; }); *made = k;
        const bool here = safe->still (a->ins, a->song) && safe->isVisible(); if (here) p.editorState.instrument = to; safe->changed(); if (here && safe->onOpenPhrase) safe->onOpenPhrase (k); safe->status ("PHRASE " + hex2 (k + 1) + " OF INSTRUMENT " + hex2 (to + 1) + " - " + (k == 0 ? juce::String ("ANY NOTE PLAYS IT") : "@" + hex2 (k + 1) + " ON A NOTE PLAYS IT"));
    }); return *made;
}
int BreakPage::variations (bool ask)
{
    if (! anyNotes (state())) { status (cur.slices.empty() ? "THERE IS NO BREAK HERE TO VARY" : "THE PREVIEW IS EMPTY - WRITE BEAT FILLS IT"); return 0; } if (proc.song.blocks.size() + 4 > (size_t) kMaxBlocks) { status ("NO ROOM FOR 4 MORE BLOCKS"); return 0; }
    auto made = std::make_shared<int> (0); auto a = asking (true, 4); juce::Component::SafePointer<BreakPage> safe (this); questions ("4 VARIATIONS", ask, a, [safe, a, made] (int to)
    {
        if (! safe) return; auto& p = safe->proc; auto& st = p.editorState; const auto& k = a->kinds; const int ticks = std::max (1, p.song.speed); std::array<BreakLabState, 4> v { a->s, a->s, a->s, a->s };
        for (int i = 0; i < 4; ++i) { const auto s1 = safe->seed = safe->seed * 2654435761u + 97u; if (i < 2) labMutate (v[(size_t) i], k, s1); else labWriteBeat (v[(size_t) i], k, s1); if (i == 3) { v[3].tool = (int) LabTool::GhostRoll; labApplyTool (v[3], k, ticks, s1); } }
        p.history.structure ("BREAK LAB: 4 VARIATIONS"); int first = -1; const int ns = (int) p.song.instruments[(size_t) to].slices.size();
        p.withLock ([&] { int at = juce::jlimit (0, (int) p.song.sequence.size(), a->seqPos + 1); if (st.seqPos >= at) st.seqPos += 4; for (const auto& s : v) { Block b = p.song.blocks[(size_t) a->block]; p.song.blocks.push_back (std::move (b)); const int nb = (int) p.song.blocks.size() - 1; if (first < 0) first = nb; labWriteInto (p.song, s, to, ns, nb, a->track, true); p.song.sequence.insert (p.song.sequence.begin() + at++, nb); } });
        safe->changed(); safe->status ("4 VARIATIONS: BLOCKS " + juce::String (first).paddedLeft ('0', 3) + "-" + juce::String (first + 3).paddedLeft ('0', 3) + " AFTER BLOCK " + juce::String (a->block).paddedLeft ('0', 3) + ", ITS OTHER TRACKS COPIED - TWO CHANGED A LITTLE, A NEW " + beatStyleName (a->s.style) + ", ONE THAT ENDS IN A GHOST ROLL"); *made = 4;
    }); return *made;
}
void BreakPage::choose (const juce::String& title, const juce::StringArray& names, int now, std::function<void (int)> fn)
{
    std::vector<MenuItem> m; juce::Component::SafePointer<BreakPage> safe (this); const int ins = instrument(); for (int k = 0; k < names.size(); ++k) m.push_back ({ names[k] + (k == now ? "  (NOW)" : ""), [safe, ins, id = proc.songInstance, k, fn] { if (safe && safe->still (ins, id)) fn (k); } }); showMenu (title, std::move (m));
}

// ---------------------------------------------------------------- mouse and keys
double BreakPage::xToSample (float x) { const double len = (double) source().data.size(); return juce::jlimit (0.0, len, (viewFrom + (x - wave.getX()) / std::max (1.0f, wave.getWidth()) * viewSpan()) * len); }
float BreakPage::markerX (int i) { const double len = std::max<double> (1.0, (double) source().data.size()); if (i < 0 || i >= (int) cur.slices.size()) return -1.0e6f; return wave.getX() + (float) ((cur.slices[(size_t) i].at / len - viewFrom) / viewSpan()) * wave.getWidth(); }
int BreakPage::sliceAt (float x) { const double p = xToSample (x); int k = -1; for (int i = 0; i < (int) state().slices.size(); ++i) if (cur.slices[(size_t) i].at <= p) k = i; return k; }
int BreakPage::markerAt (float x) { int best = -1; float d = std::max (4.0f, modern::live().s (5)); for (int i = 0; i < (int) state().slices.size(); ++i) if (const float e = std::abs (markerX (i) - x); e <= d) { d = e; best = i; } return best; }
void BreakPage::mouseMove (const juce::MouseEvent& e) { setMouseCursor (wave.contains (e.position) && markerAt (e.position.x) > 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor); }
void BreakPage::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! wave.contains (e.position)) { juce::Component::mouseWheelMove (e, w); return; }
    if (e.mods.isCommandDown()) { const int z = w.deltaY > 0 ? std::min (32, zoom * 2) : std::max (1, zoom / 2); if (z == zoom || w.isInertial) return; const double f = (e.position.x - wave.getX()) / std::max (1.0f, wave.getWidth()), at = viewFrom + f * viewSpan(); zoom = z; viewFrom = juce::jlimit (0.0, 1.0 - viewSpan(), at - f * viewSpan()); refresh(); repaint(); return; }
    if (zoom == 1) return; const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; viewFrom = juce::jlimit (0.0, 1.0 - viewSpan(), viewFrom - d * viewSpan() * 0.6); repaint (wave.getSmallestIntegerContainer());
}
void BreakPage::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus(); dragMarker = -1; dragMoved = false; if (state().slices.empty()) return;
    if (steps.contains (e.position))
    {
        for (int b = 0; b < cur.patternBars; ++b) { const auto r = stepRect (b * 16); if (juce::Rectangle<float> (steps.getX(), r.getY(), barW, r.getHeight()).contains (e.position)) { bar = b; step = b * 16 + step % 16; status ("BAR " + juce::String (b + 1) + " PICKED: FOR RE-ROLL BAR, COPY BAR AND PASTE BAR"); repaint(); return; } }
        for (int l = 0; l < cur.patternLines(); ++l) if (stepRect (l).contains (e.position)) { if (e.mods.isPopupMenu()) { step = l; bar = l / 16; edit ("BREAK LAB: CLEAR STEP", false, [l] (BreakLabState& s) { s.pattern[(size_t) l] = {}; s.canRevert = false; }); return; } pickStep (l); if (played (cur.pattern[(size_t) l]) && hearing != Hearing::Pattern && e.getNumberOfClicks() == 1) playSlice (selectedMarker); return; }
        return;
    }
    if (liveTab()) for (int k = 0; k < kLayerSlots; ++k) if (card[(size_t) k].contains (e.position)) { pickLayer (k); if (e.getNumberOfClicks() == 2) slotBrowse[k].onClick(); return; }   // (PW.20)
    if (! wave.contains (e.position)) return; const int m = markerAt (e.position.x), s = sliceAt (e.position.x);
    if (e.mods.isPopupMenu())
    {
        juce::Component::SafePointer<BreakPage> safe (this); std::vector<MenuItem> items; const int pos = (int) xToSample (e.position.x), at = m > 0 ? m : s; if (at < 0) return; pickSlice (at);
        for (auto k : { HitKind::Kick, HitKind::Snare, HitKind::Hat, HitKind::Other }) items.push_back ({ "IT IS " + juce::String (k == HitKind::Other ? "SOMETHING ELSE" : "A " + kindName (k)), [safe, at, k] { if (safe) safe->edit ("BREAK LAB: SLICE " + juce::String (at + 1) + "'S KIND", false, [&] (BreakLabState& q) { if (at < (int) q.slices.size()) q.slices[(size_t) at].kind = (int) k; }); } });
        items.push_back ({ cur.slices[(size_t) at].lock ? "UNLOCK IT" : "LOCK IT", [safe] { if (safe) safe->lockBtn.onClick(); } }); if (m <= 0) items.push_back ({ "ADD A MARKER HERE", [safe, pos] { if (safe) safe->addMarker (pos); } }); if (at > 0) items.push_back ({ "DELETE ITS MARKER", [safe, at] { if (safe) safe->deleteMarker (at); } }); showMenu ("SLICE " + two (at + 1), std::move (items)); return;
    }
    if (m > 0) { if (e.mods.isAltDown()) { deleteMarker (m); return; } pickSlice (m); dragMarker = m; if (cur.slices[(size_t) m].lock) { dragMarker = -1; status ("SLICE " + two (m + 1) + " IS LOCKED: IT STAYS WHERE IT IS"); } else status ("SLICE " + two (m + 1) + ": DRAG ITS MARKER, LEFT / RIGHT NUDGES IT, DOUBLE-CLICK TAKES IT AWAY"); return; }
    if (s < 0) return; pickSlice (s); if (e.getNumberOfClicks() == 1) playSlice (s);
}
// (a drag is one undo step, made when it ends)
void BreakPage::mouseDrag (const juce::MouseEvent& e) { if (dragMarker <= 0 || (! dragMoved && e.getDistanceFromDragStart() < 3)) return; const int at = (int) std::lround (xToSample (e.position.x)); if (! dragMoved) dragFrom = state().slices[(size_t) dragMarker].at; const auto& in = source(); dragMoved = true; labMove (in, cur, dragMarker, at); refresh(); repaint(); }
void BreakPage::mouseUp (const juce::MouseEvent&)
{
    if (dragMarker <= 0) return; const int m = std::exchange (dragMarker, -1); if (! std::exchange (dragMoved, false)) return; const int at = cur.slices[(size_t) m].at; cur.slices[(size_t) m].at = dragFrom;
    edit ("BREAK LAB: MOVE SLICE " + juce::String (m + 1), false, [&] (BreakLabState& s, const Instrument& in) { labMove (in, s, m, at); }); status ("SLICE " + two (m + 1) + " STARTS AT " + juce::String (juce::roundToInt (at * 1000.0 / labRate (source()))) + " MS");
}
void BreakPage::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || state().slices.empty()) return;
    if (steps.contains (e.position)) { for (int l = 0; l < cur.patternLines(); ++l) if (stepRect (l).contains (e.position)) { const int k = selectedMarker; edit ("BREAK LAB: STEP", false, [l, k] (BreakLabState& s) { Cell c; c.note = (uint8_t) noteForSlice (k, (int) s.slices.size()); c.instr = 1; s.pattern[(size_t) l] = c; s.canRevert = false; }); step = l; status (stepText (l)); return; } return; }
    if (! wave.contains (e.position)) return; const int m = markerAt (e.position.x); if (m > 0) { deleteMarker (m); return; } if (m == 0) { status ("THE FIRST MARKER ALWAYS STAYS AT THE START"); return; } addMarker ((int) std::lround (xToSample (e.position.x)));
}
bool BreakPage::keyPressed (const juce::KeyPress& k)
{
    using KP = juce::KeyPress; const int c = k.getKeyCode(); const auto mods = k.getModifiers(); if (c == KP::escapeKey) { if (working()) { stopSound(); dropBuild(); return true; } if (onClose) onClose(); return true; }
    if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown()) return false;
    if (c == KP::spaceKey) { if (proc.player.isPlaying()) proc.withLock ([&] { proc.player.stop(); }); else if (hearing == Hearing::Pattern) stopSound(); else playPattern(); return true; }
    if (state().slices.empty()) return false;
    if (c == KP::deleteKey || c == KP::backspaceKey) return deleteMarker (selectedMarker); if (c == KP::upKey) { pickSlice (selectedMarker - 1); return true; } if (c == KP::downKey) { pickSlice (selectedMarker + 1); return true; }
    if (c == KP::leftKey || c == KP::rightKey)
    {
        const int i = selectedMarker; if (i == 0) { status ("THE FIRST MARKER ALWAYS STAYS AT THE START"); return true; } if (cur.slices[(size_t) i].lock) { status ("SLICE " + two (i + 1) + " IS LOCKED: IT STAYS WHERE IT IS"); return true; }
        const int by = std::max (1, (int) ((double) source().data.size() * viewSpan() / std::max (1.0f, wave.getWidth()))) * (mods.isShiftDown() ? 10 : 1); moveMarker (i, cur.slices[(size_t) i].at + (c == KP::leftKey ? -by : by)); status ("SLICE " + two (i + 1) + " STARTS AT " + juce::String (cur.slices[(size_t) i].at * 1000.0 / labRate (source()), 1) + " MS"); return true;
    }
    return false;
}
} // namespace prv::ui
